#include <QtWidgets/QWidget>
#include <QtCore/QProcess>
#include <QtCore/QFile>
#include <QtCore/QTextStream>
#include <QtCore/QDateTime>
#include <QtCore/QDebug>
#include <QtCore/QSettings>
#include <X11/Xlib.h>
#include <sys/socket.h>
#include <errno.h>
#include <sys/un.h>
#include <unistd.h>
#include <libgen.h>
#include <dlfcn.h>
#include <wlxplugin.h>

#define DEBUG_LOGGING false

const char* socketPath = "/tmp/viewer_socket";
static char cfg_path[PATH_MAX];
static char plug_path[PATH_MAX];
const char* cfg_file = "settings.ini";

void logMessage(const char* source, const QString& message) {
    if (!DEBUG_LOGGING) return;
    QFile logFile("/tmp/viewer_plugin.log");
    if (!logFile.open(QIODevice::Append | QIODevice::Text)) {
        qDebug() << "Failed to open log file: /tmp/viewer_plugin.log";
        return;
    }
    QTextStream out(&logFile);
    out << "[" << QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss.zzz") << "] [" << source << "] " << (message.isEmpty() || message.isNull() ? "(empty or null QString)" : message) << "\n";
}

#define LOG(msg) logMessage("plugin", msg)

static Display* displayHandle = NULL;
static Window viewerWindow = 0;
static QWidget* container = NULL;
static int clientSocket = -1;
static QProcess* viewerProcess = NULL;
static QString currentFile;
static int defaultWidgetWidth, defaultWidgetHeight;

class pluginWidget : public QWidget {
public:
    pluginWidget(QWidget* parent) : QWidget(parent) {}
protected:
    void resizeEvent(QResizeEvent* event) override {
        QWidget::resizeEvent(event);
        if (viewerWindow && displayHandle) {
            XResizeWindow(displayHandle, viewerWindow, width(), height());
            XSync(displayHandle, False);
            LOG(QString("Resized viewer window to %1x%2").arg(width()).arg(height()));

            if (defaultWidgetWidth != width() && defaultWidgetHeight != height()) {
                QSettings settings(cfg_path, QSettings::IniFormat);
                settings.beginGroup("common");
                settings.setValue("default_widget_width", width());
                settings.setValue("default_widget_height", height());
                settings.endGroup();
                LOG(QString("Saved window size: %1x%2").arg(width()).arg(height()));
            }
        }
    }
};

static bool startSocketClient() {
    LOG("Attempting to connect to socket");
    if (clientSocket < 0) {
        clientSocket = socket(AF_UNIX, SOCK_STREAM, 0);
        if (clientSocket < 0) {
            LOG(QString("Failed to create client socket: %1").arg(strerror(errno)));
            return false;
        }
        int opt = 1;
        setsockopt(clientSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    }
    struct sockaddr_un addr;
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, socketPath);
    if (connect(clientSocket, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        LOG(QString("Failed to connect to viewer socket: %1").arg(strerror(errno)));
        ::close(clientSocket);
        clientSocket = -1;
        return false;
    }
    LOG("Connected to viewer socket");
    return true;
}

static bool isSocketValid(int socket) {
    int error = 0;
    socklen_t len = sizeof(error);
    int ret = getsockopt(socket, SOL_SOCKET, SO_ERROR, &error, &len);
    return ret == 0 && error == 0;
}

static void sendSocketCommand(const QString& command) {
    if (clientSocket < 0 && !startSocketClient()) {
        LOG("Failed to start socket client");
        return;
    }

    if (!isSocketValid(clientSocket)) {
        LOG("Socket invalid, closing and reconnecting");
        ::close(clientSocket);
        clientSocket = -1;
        if (!startSocketClient()) {
            LOG("Failed to reconnect to socket");
            return;
        }
    }

    QByteArray data = command.toUtf8();
    LOG(QString("Sending command: %1").arg(QString(data)));
    ssize_t bytesSent = write(clientSocket, data.constData(), data.size());
    LOG(QString("Sent %1 bytes").arg(bytesSent));
    if (bytesSent < 0) {
        LOG(QString("Send error: %1").arg(strerror(errno)));
    }
    LOG(QString("Sent socket command: %1").arg(QString(data)));
}

HWND DCPCALL ListLoad(HWND parentWin, char* fileToLoad, int showFlags) {
    QSettings settings(cfg_path, QSettings::IniFormat);
    settings.beginGroup("common");
    QString viewerPath = settings.value("viewer_path", QString(plug_path) + "/viewer").toString();
    defaultWidgetWidth = settings.value("default_widget_width", 800).toInt();
    defaultWidgetHeight = settings.value("default_widget_height", 600).toInt();
    settings.endGroup();

    container = new pluginWidget((QWidget*)parentWin);
    container->setAttribute(Qt::WA_NativeWindow);
    container->setMinimumSize(defaultWidgetWidth, defaultWidgetHeight);
    container->resize(defaultWidgetWidth, defaultWidgetHeight);
    container->show();
    WId containerWin = container->winId(); 
    LOG(QString("Created container with winId: %1").arg(containerWin));

    displayHandle = XOpenDisplay(NULL);
    if (!displayHandle) {
        LOG("Cannot open display");
        delete container;
        return 0;
    }

    if (!viewerProcess) {
        viewerProcess = new QProcess();
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        settings.beginGroup("env");
        QStringList envKeys = settings.childKeys();
        for (const QString& key : envKeys) {
            env.insert(key, settings.value(key).toString());
        }
        settings.endGroup();
        viewerProcess->setProcessEnvironment(env);

        viewerProcess->setProcessChannelMode(QProcess::MergedChannels);
        QStringList args;
        args << fileToLoad << "--reparent" << QString::number(containerWin)
             << "--socket" << socketPath << "--width" << QString::number(defaultWidgetWidth) << "--height" << QString::number(defaultWidgetHeight);
        LOG(QString("Starting viewer with args: %1").arg(args.join(" ")));
        viewerProcess->start(viewerPath, args);

        // QObject::connect(viewerProcess, static_cast<void (QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished),
        //     [=](int exitCode, QProcess::ExitStatus exitStatus) {
        //         LOG(QString("Viewer process finished with code %1, status %2").arg(exitCode).arg(exitStatus));
        //         ListCloseWindow((HWND)container);
        //     });

        if (!viewerProcess->waitForStarted(5000)) {
            LOG(QString("Failed to start viewer: %1").arg(viewerProcess->errorString()));
            XCloseDisplay(displayHandle);
            delete container;
            delete viewerProcess;
            viewerProcess = NULL;
            return 0;
        }

        if (!viewerProcess->waitForReadyRead(5000)) {
            LOG(QString("Failed to read output from viewer: %1").arg(viewerProcess->errorString()));
            viewerProcess->terminate();
            XCloseDisplay(displayHandle);
            delete container;
            delete viewerProcess;
            viewerProcess = NULL;
            return 0;
        }

        while (viewerProcess->canReadLine()) {
            QString line = viewerProcess->readLine().trimmed();
            LOG(QString("Read from viewer: %1").arg(line));
            if (line.startsWith("WINDOW_ID:")) {
                viewerWindow = line.mid(10).toULong();
                LOG(QString("Received Window ID: %1").arg(viewerWindow));
                XReparentWindow(displayHandle, viewerWindow, containerWin, 0, 0);
                XMapWindow(displayHandle, viewerWindow);
                XSync(displayHandle, False);
                LOG("Reparented viewer window to container");
                break;
            }
        }

        if (!viewerWindow) {
            LOG("Failed to get Window ID from viewer");
            QString errorOutput = viewerProcess->readAll();
            if (!errorOutput.isEmpty()) {
                LOG(QString("viewer error output: %1").arg(errorOutput));
            }
            viewerProcess->terminate();
            XCloseDisplay(displayHandle);
            delete container;
            delete viewerProcess;
            viewerProcess = NULL;
            return 0;
        }

        currentFile = fileToLoad;
        startSocketClient();
    }

    return (HWND)container;
}

int DCPCALL ListLoadNext(HWND parentWin, HWND pluginWin, char* fileToLoad, int showFlags) {
    if (clientSocket >= 0) {
        LOG("Socket is open before sending");
    } else {
        LOG("Socket is closed, attempting to reconnect");
    }
    LOG(QString("ListLoadNext called with file: %1, ShowFlags: %2").arg(fileToLoad).arg(showFlags));
    if (currentFile == fileToLoad) {
        LOG(QString("File %1 already opened, skipping").arg(fileToLoad));
        return LISTPLUGIN_OK;
    }
    usleep(100000);
    sendSocketCommand("OPEN_FILE:" + QString(fileToLoad));
    currentFile = fileToLoad;
    return LISTPLUGIN_OK;
}

void DCPCALL ListCloseWindow(HWND listWin) {
    if (clientSocket >= 0) {
        ::close(clientSocket);
        clientSocket = -1;
        LOG("Closed socket connection");
    }
    if (viewerProcess) {
        viewerProcess->terminate();
        viewerProcess->waitForFinished(3000);
        LOG("Terminated viewer process");
        delete viewerProcess;
        viewerProcess = NULL;
    }
    if (displayHandle) {
        XCloseDisplay(displayHandle);
        displayHandle = NULL;
        viewerWindow = 0;
        LOG("Closed X11 display");
    }
    if (container) {
        delete container;
        container = NULL;
    }
}

void DCPCALL ListGetDetectString(char* detectString, int maxLen) {
    strncpy(detectString, DETECT_STRING, maxLen);
    LOG("Provided detect string");
}

void DCPCALL ListSetDefaultParams(ListDefaultParamStruct* dps) {
    Dl_info dlInfo;
    memset(&dlInfo, 0, sizeof(dlInfo));
    memset(cfg_path, 0, PATH_MAX);
    memset(plug_path, 0, PATH_MAX);

    if (dladdr((void*)ListSetDefaultParams, &dlInfo) != 0) {
        strncpy(cfg_path, dlInfo.dli_fname, PATH_MAX - 1);
        cfg_path[PATH_MAX - 1] = '\0';
        char* dir = dirname(strdup(cfg_path));
        strncpy(plug_path, dir, PATH_MAX - 1);
        plug_path[PATH_MAX - 1] = '\0';
        free(dir);
        char* pos = strrchr(cfg_path, '/');
        if (pos) {
            strcpy(pos + 1, cfg_file);
        }
        LOG(QString("Set cfg_path: %1, plug_path: %2").arg(cfg_path).arg(plug_path));
    } else {
        LOG("Failed to get plugin path via dladdr");
    }
}