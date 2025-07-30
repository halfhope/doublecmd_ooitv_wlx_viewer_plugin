#include <X11/Xlib.h>
#include <X11/Intrinsic.h>
#include <X11/keysym.h>
#include <Xm/Xm.h>
#include <Xm/TextF.h>
#include <Xm/PushB.h>
#include <Xm/Form.h>
#include <Xm/MessageB.h>
#include <Xm/DialogS.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/timerfd.h>
#include <sys/time.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <chrono>
#include <cerrno>
#include <cstring>
#include "xsccvw.h"

#define DEBUG_LOGGING false

void logMessage(const std::string& message) {
    if (!DEBUG_LOGGING) return;
    std::ofstream logFile("/tmp/viewer_plugin.log", std::ios::app);
    if (!logFile.is_open()) {
        std::cerr << "Failed to open log file: /tmp/viewer_plugin.log" << std::endl;
        return;
    }
    auto now = std::chrono::system_clock::now();
    auto now_c = std::chrono::system_clock::to_time_t(now);
    char timeStr[64];
    std::strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M:%S", std::localtime(&now_c));
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;
    logFile << "[" << timeStr << "." << ms.count() << "] [viewer] " << message << std::endl;
}

std::string getReasonString(int reason) {
    switch (reason) {
        case SCCVW_SELCHANGE: return "SCCVW_SELCHANGE";
        case SCCVW_DISPLAYCHANGE: return "SCCVW_DISPLAYCHANGE";
        case SCCVW_VIEWTHISFILE: return "SCCVW_VIEWTHISFILE";
        case SCCVW_FILECHANGE: return "SCCVW_FILECHANGE";
        case SCCVW_ANNOTATIONEVENT: return "SCCVW_ANNOTATIONEVENT";
        case SCCVW_OPTIONCHANGE: return "SCCVW_OPTIONCHANGE";
        case SCCVW_DOHELP: return "SCCVW_DOHELP";
        case SCCVW_CONTEXTMENU: return "SCCVW_CONTEXTMENU";
        case SCCVW_ENABLEAPP: return "SCCVW_ENABLEAPP";
        case SCCVW_SETVSCROLLPOSITION: return "SCCVW_SETVSCROLLPOSITION";
        case SCCVW_SETVSCROLLPAGESIZE: return "SCCVW_SETVSCROLLPAGESIZE";
        case SCCVW_SETVSCROLLRANGE: return "SCCVW_SETVSCROLLRANGE";
        case SCCVW_SETVSCROLLSTATE: return "SCCVW_SETVSCROLLSTATE";
        case SCCVW_SETHSCROLLPOSITION: return "SCCVW_SETHSCROLLPOSITION";
        case SCCVW_SETHSCROLLPAGESIZE: return "SCCVW_SETHSCROLLPAGESIZE";
        case SCCVW_SETHSCROLLRANGE: return "SCCVW_SETHSCROLLRANGE";
        case SCCVW_SETHSCROLLSTATE: return "SCCVW_SETHSCROLLSTATE";
        case SCCVW_KEYDOWN: return "SCCVW_KEYDOWN";
        case SCCVW_WM_HELP: return "SCCVW_WM_HELP";
        case SCCVW_WM_CONTEXTMENU: return "SCCVW_WM_CONTEXTMENU";
        case SCCVW_RAWTEXTEVENT: return "SCCVW_RAWTEXTEVENT";
        case SCCVW_BAILOUT: return "SCCVW_BAILOUT";
        case SCCVW_READAHEADDONE: return "SCCVW_READAHEADDONE";
        case SCCVW_TMPCREATE: return "SCCVW_TMPCREATE";
        case SCCVW_MAPPROB: return "SCCVW_MAPPROB";
        case SCCVW_INFOMESSAGE: return "SCCVW_INFOMESSAGE";
        case SCCVW_SETVSCROLLRANGEMIN: return "SCCVW_SETVSCROLLRANGEMIN";
        case SCCVW_SETVSCROLLRANGEMAX: return "SCCVW_SETVSCROLLRANGEMAX";
        case SCCVW_GETFILEACCESSDATA: return "SCCVW_GETFILEACCESSDATA";
        case SCCVW_UPDATESCREEN: return "SCCVW_UPDATESCREEN";
        case SCCVW_DRAMAMINE_1: return "SCCVW_DRAMAMINE_1";
        default: return "UNKNOWN_REASON_" + std::to_string(reason);
    }
}

std::string explainMessage(SccViewerCallbackStruct* cb) {
    switch (cb->reason) {
        case SCCVW_INFOMESSAGE:
            switch (cb->lParam) {
                case SCCVW_INFO_EQUATION: return "File contained equations";
                case SCCVW_INFO_BADCOMPRESSION: return "Graphic uses unsupported compression method";
                case SCCVW_INFO_BADCOLORSPACE: return "Graphic uses unsupported color space";
                case SCCVW_INFO_FORMS: return "Document used forms";
                case SCCVW_INFO_MISSINGMAP: return "PDF document lacked toUnicode table";
                case SCCVW_INFO_VERTICALTEXT: return "Vertical text was present";
                case SCCVW_INFO_TEXTEFFECTS: return "Unsupported text effects present (e.g., Word Art)";
                case SCCVW_INFO_RTTOLFTTABLES: return "Table has right-to-left columns";
                case SCCVW_INFO_ALIASEDFONT: return "Font was missing but font alias was used";
                case SCCVW_INFO_MISSINGFONT: return "Required font is missing on the system";
                case SCCVW_INFO_SUBDOCFAILED: return "Error found in subdocument";
                case SCCVW_INFO_TYPETHREEFONT: return "Type 3 font detected";
                default: return "";
            }
        case SCCVW_BAILOUT:
            switch (cb->lParam) {
                case SCCVW_BAILOUT_BADCREDENTIALS: return "Provided password is invalid";
                case SCCVW_BAILOUT_BADFILE: return "File being viewed is invalid for this type";
                case SCCVW_BAILOUT_CANCEL: return "OEM responded to callback requiring file processing cancellation";
                case SCCVW_BAILOUT_DIVIDEBYZERO: return "Attempted division by zero";
                case SCCVW_BAILOUT_DRMFILE: return "File is DRM protected";
                case SCCVW_BAILOUT_EMPTYFILE: return "File has no data to display";
                case SCCVW_BAILOUT_FILECHANGED: return "File was modified and is no longer valid";
                case SCCVW_BAILOUT_FILEOPENFAILED: return "Problem occurred with header information";
                case SCCVW_BAILOUT_FILTERTIMEOUT: return "Filter timed out";
                case SCCVW_BAILOUT_GPFAULT: return "General protection fault occurred";
                case SCCVW_BAILOUT_MEMORY: return "Memory allocation error occurred";
                case SCCVW_BAILOUT_MISSINGELEMENT: return "Other files were needed that are not available";
                case SCCVW_BAILOUT_NODATATORENDER: return "No data to render in this format";
                case SCCVW_BAILOUT_NOENGINE: return "Rendering engine required for this type is unavailable";
                case SCCVW_BAILOUT_NOFILTER: return "Filter for this file type is not installed";
                case SCCVW_BAILOUT_NOSUPPORTEDFILE: return "This file type is not supported";
                case SCCVW_BAILOUT_OTHEREXCEPTION: return "Undetermined system exception occurred";
                case SCCVW_BAILOUT_PROTECTEDFILE: return "File being viewed is password protected";
                case SCCVW_BAILOUT_STREAMBAIL: return "Problem occurred in the filter";
                case SCCVW_BAILOUT_SUPFILEOPENFAILS: return "Problem occurred opening supplemental files";
                case SCCVW_BAILOUT_UNKNOWN: return "General error";
                case SCCVW_BAILOUT_UNKNOWNNOTVIEWED: return "File type is unknown, and option is set to not display unknown file types";
                case SCCVW_BAILOUT_WRITEERROR: return "Write error occurred during viewing";
                default: return "";
            }
        default: return "";
    }
}

class ViewerWidget {
public:
    XtAppContext appContext = nullptr;
    ViewerWidget(const std::string& fileName, unsigned long reparentId, const std::string& socketPath, int width, int height)
        : fileName(fileName), reparentId(reparentId), socketPath(socketPath) {
        displayHandle = XOpenDisplay(nullptr);
        if (!displayHandle) {
            logMessage("Error: Failed to open X11 display");
            exit(1);
        }

        int argc = 0;
        char* argv[] = {nullptr};
        topLevel = XtVaAppInitialize(&appContext, const_cast<char*>("sccViewer"), NULL, 0, &argc, argv, NULL, NULL);
        if (!topLevel) {
            logMessage("Failed to initialize Xt application");
            XCloseDisplay(displayHandle);
            exit(1);
        }

        viewerWidgetHandle = XtVaCreateManagedWidget(const_cast<char*>("sccViewerWidget"),
            sccViewerWidgetClass, topLevel,
            XtNsccViewerScrollBarWidth, 20,
            XtNwidth, width,
            XtNheight, height,
            NULL
        );
        
        if (!viewerWidgetHandle) {
            logMessage("Failed to create viewer widget");
            XtDestroyWidget(topLevel);
            XCloseDisplay(displayHandle);
            exit(1);
        }

        XtAddCallback(viewerWidgetHandle, XtNsccViewerCallback, sccCallback, this);
        XtRealizeWidget(topLevel);
        Window topLevelWin = XtWindow(topLevel);
        if (reparentId) {
            XReparentWindow(displayHandle, topLevelWin, reparentId, 0, 0);
            logMessage("Reparented window ID: " + std::to_string(topLevelWin) + " to parent: " + std::to_string(reparentId));
        }
        XMapWindow(displayHandle, topLevelWin);
        XSync(displayHandle, False);
        logMessage("Widget realized with size: " + std::to_string(width) + "x" + std::to_string(height));

        std::cout << "WINDOW_ID:" << topLevelWin << std::endl;
        logMessage("Window ID sent to stdout: " + std::to_string(topLevelWin));

        openFile(fileName);
        startSocketServer();

        XtAppAddTimeOut(appContext, 100, idleTimerCallback, this);
        XtAppAddTimeOut(appContext, 10, x11EventTimerCallback, this);
    }

    ~ViewerWidget() {
        if (searchDialog) {
            XtDestroyWidget(searchDialog);
        }
        if (topLevel) {
            XtDestroyWidget(topLevel);
        }
        if (serverSocket >= 0) {
            ::close(serverSocket);
        }
        if (displayHandle) {
            XCloseDisplay(displayHandle);
        }
    }

private:
    Widget topLevel = nullptr;
    Widget viewerWidgetHandle = nullptr;
    Widget searchDialog = nullptr;
    Display* displayHandle = nullptr;
    std::string fileName;
    unsigned long reparentId;
    std::string socketPath;
    int serverSocket = -1;
    std::string lastSearchText;
    bool lastSearchForward = true;

    static void mapDialogCallback(Widget dialog, XtPointer clientData, XtPointer callData) {
        ViewerWidget* self = static_cast<ViewerWidget*>(clientData);
        Dimension parentWidth, parentHeight;
        Position parentX, parentY;

        XtVaGetValues(self->viewerWidgetHandle,
            XmNwidth, &parentWidth,
            XmNheight, &parentHeight,
            XmNx, &parentX,
            XmNy, &parentY,
        NULL);

        Window child;
        int screenX, screenY;
        XTranslateCoordinates(self->displayHandle, XtWindow(self->viewerWidgetHandle), 
            RootWindow(self->displayHandle, DefaultScreen(self->displayHandle)),
            0, 0, &screenX, &screenY, &child);

        Dimension dialogWidth, dialogHeight;
        // XtVaGetValues(self->searchDialog,
        //     XmNwidth, &dialogWidth,
        //     XmNheight, &dialogHeight,
        // NULL);
        // Instead of this i decide to use fixed values
        dialogWidth = 310;
        dialogHeight = 150;

        int x = screenX + static_cast<int>(parentWidth - dialogWidth) / 2;
        int y = screenY + static_cast<int>(parentHeight - dialogHeight) / 2;

        int screenWidth = DisplayWidth(self->displayHandle, DefaultScreen(self->displayHandle));
        int screenHeight = DisplayHeight(self->displayHandle, DefaultScreen(self->displayHandle));
        x = std::max(0, std::min(x, screenWidth - static_cast<int>(dialogWidth)));
        y = std::max(0, std::min(y, screenHeight - static_cast<int>(dialogHeight)));

        XtVaSetValues(dialog,
            XmNx, x,
            XmNy, y,
        NULL);

        logMessage("showSearchDialog: ScreenX=" + std::to_string(screenX) + 
            ", ScreenY=" + std::to_string(screenY) + 
            ", PW=" + std::to_string(parentWidth) + 
            ", PH=" + std::to_string(parentHeight) + 
            ", DW=" + std::to_string(dialogWidth) + 
            ", DH=" + std::to_string(dialogHeight) + 
            ", SetX=" + std::to_string(x) + 
            ", SetY=" + std::to_string(y));
    }

    void showSearchDialog() {
        if (searchDialog && XtIsManaged(searchDialog)) {

            XtPopup(searchDialog, XtGrabExclusive);
            Widget textField = XtNameToWidget(XtNameToWidget(searchDialog, const_cast<char*>("searchForm")), 
                const_cast<char*>("searchText"));
            if (textField) {
                XtSetKeyboardFocus(searchDialog, textField);
                XmProcessTraversal(textField, XmTRAVERSE_CURRENT);
                logMessage("Search dialog popped up, focus set to searchText");
            } else {
                logMessage("Error: Failed to find searchText widget for focus");
            }
            return;
        } else if (searchDialog) {
            XtDestroyWidget(searchDialog);
            searchDialog = nullptr;
            logMessage("Existing search dialog destroyed before recreation");
        }

        searchDialog = XmCreateDialogShell(topLevel, const_cast<char*>("searchDialogShell"), NULL, 0);

        XtVaSetValues(searchDialog,
            XmNtitle, const_cast<char*>("Search Text"),
            XmNallowShellResize, false,
            XmNdefaultPosition, false,
            XmNminWidth, 310,
            XmNminHeight, 90,
            NULL);

        XtAddCallback(searchDialog, XmNpopupCallback, mapDialogCallback, this);
        logMessage("popupCallback registered for searchDialog");

        Widget form = XtVaCreateManagedWidget(const_cast<char*>("searchForm"),
            xmFormWidgetClass, searchDialog,
            XmNfractionBase, 100,
            NULL);
        logMessage("searchForm created: " + std::to_string((uintptr_t)form));

        Widget textField = XtVaCreateManagedWidget(const_cast<char*>("searchText"),
            xmTextFieldWidgetClass, form,
            XmNtopAttachment, XmATTACH_FORM,
            XmNtopOffset, 10,
            XmNleftAttachment, XmATTACH_FORM,
            XmNleftOffset, 10,
            XmNrightAttachment, XmATTACH_FORM,
            XmNrightOffset, 10,
            XmNtraversalOn, True,  
            NULL);
        XtAddCallback(textField, XmNactivateCallback, searchButtonCallback, this);

        Widget searchButton = XtVaCreateManagedWidget(const_cast<char*>("Search"),
            xmPushButtonWidgetClass, form,
            XmNtopAttachment, XmATTACH_WIDGET,
            XmNtopWidget, textField,
            XmNtopOffset, 10,
            XmNleftAttachment, XmATTACH_POSITION,
            XmNleftPosition, 10,
            XmNrightAttachment, XmATTACH_POSITION,
            XmNrightPosition, 45,
            XmNbottomAttachment, XmATTACH_FORM,
            XmNbottomOffset, 10,
            XmNtraversalOn, True,
            NULL);
        XtAddCallback(searchButton, XmNactivateCallback, searchButtonCallback, this);

        Widget cancelButton = XtVaCreateManagedWidget(const_cast<char*>("Cancel"),
            xmPushButtonWidgetClass, form,
            XmNtopAttachment, XmATTACH_WIDGET,
            XmNtopWidget, textField,
            XmNtopOffset, 10,
            XmNleftAttachment, XmATTACH_POSITION,
            XmNleftPosition, 55,
            XmNrightAttachment, XmATTACH_POSITION,
            XmNrightPosition, 90,
            XmNbottomAttachment, XmATTACH_FORM,
            XmNbottomOffset, 10,
            XmNtraversalOn, True,
            NULL);
        XtAddCallback(cancelButton, XmNactivateCallback, [](Widget, XtPointer clientData, XtPointer) {
            ViewerWidget* self = static_cast<ViewerWidget*>(clientData);
            XtPopdown(self->searchDialog);
            logMessage("Search dialog cancelled");
        }, this);
        if (!lastSearchText.empty()) {
            XmTextFieldSetString(textField, const_cast<char*>(lastSearchText.c_str()));
            XmTextFieldSetSelection(textField, 0, lastSearchText.length(), CurrentTime);
        }
        XtVaSetValues(form, 
            XmNinitialFocus, textField, 
            XmNkeyboardFocusPolicy, XmEXPLICIT, 
            NULL);

        XtManageChild(form);
        logMessage("form managed");

        XtPopup(searchDialog, XtGrabExclusive);
        logMessage("Search dialog created and shown");

        XtSetKeyboardFocus(searchDialog, textField);
        XmProcessTraversal(textField, XmTRAVERSE_CURRENT);
        logMessage("Initial focus set to searchText field");
    }

    static void searchButtonCallback(Widget widget, XtPointer clientData, XtPointer callData) {
        ViewerWidget* self = static_cast<ViewerWidget*>(clientData);
        Widget form = XtNameToWidget(self->searchDialog, const_cast<char*>("searchForm"));
        if (!form) {
            logMessage("Error: Failed to find searchForm widget");
            return;
        }
        Widget textField = XtNameToWidget(form, const_cast<char*>("searchText"));
        if (!textField) {
            logMessage("Error: Failed to find searchText widget");
            return;
        }
        char* searchText = XmTextFieldGetString(textField);
        if (searchText && strlen(searchText) > 0) {
            self->lastSearchText = searchText;
            self->performSearch(SCCVW_SEARCHNOCASE | SCCVW_SEARCHCURRENT | SCCVW_SEARCHFORWARD);
            logMessage("Search initiated for text: " + self->lastSearchText);
        } else {
            logMessage("Empty search text entered");
        }
        XtFree(searchText);
        XtPopdown(self->searchDialog);
    }

    void performSearch(VTDWORD searchOptions) {
        SCCVWSEARCHINFO40 searchStruct = {};
        searchStruct.dwSize = sizeof(SCCVWSEARCHINFO40);
        searchStruct.siTextLen = std::min(lastSearchText.length(), (size_t)79);
        strncpy((char*)searchStruct.siText, lastSearchText.c_str(), searchStruct.siTextLen);
        searchStruct.siText[searchStruct.siTextLen] = '\0'; 

        searchStruct.siType = SCCVW_SEARCHNOCASE; 
        if (searchOptions & SCCVW_SEARCHCASE && !(searchOptions & SCCVW_SEARCHNOCASE)) {
            searchStruct.siType = SCCVW_SEARCHCASE;
        }

        searchStruct.siFrom = SCCVW_SEARCHCURRENT; 
        if (searchOptions & SCCVW_SEARCHTOP && !(searchOptions & (SCCVW_SEARCHCURRENT | SCCVW_SEARCHBOTTOM))) {
            searchStruct.siFrom = SCCVW_SEARCHTOP;
        } else if (searchOptions & SCCVW_SEARCHBOTTOM && !(searchOptions & (SCCVW_SEARCHTOP | SCCVW_SEARCHCURRENT))) {
            searchStruct.siFrom = SCCVW_SEARCHBOTTOM;
        }

        searchStruct.siDirection = SCCVW_SEARCHFORWARD; 
        if (searchOptions & SCCVW_SEARCHBACK && !(searchOptions & SCCVW_SEARCHFORWARD)) {
            searchStruct.siDirection = SCCVW_SEARCHBACK;
        }

        VTDWORD result = XsccViewerAcceptMessage(viewerWidgetHandle, SCCVW_SEARCH, 0, (VTSYSVAL)&searchStruct);
        if (result == 0) {
            lastSearchForward = (searchStruct.siDirection == SCCVW_SEARCHFORWARD);
            logMessage("Search successful for text: " + lastSearchText);
        } else if (result == 1) {
            logMessage("No matches found for text: " + lastSearchText);
        } else {
            logMessage("Search failed with error: " + std::to_string(result));
        }
    }

    void findNext() {
        if (lastSearchText.empty()) {
            logMessage("No previous search text, opening search dialog");
            showSearchDialog();
            return;
        }
        VTDWORD direction = lastSearchForward ? SCCVW_SEARCHFORWARD : SCCVW_SEARCHSAME;
        VTDWORD result = XsccViewerAcceptMessage(viewerWidgetHandle, SCCVW_SEARCHNEXT, reinterpret_cast<VTSYSVAL>(direction), 0);
        if (result == 0) {
            logMessage("Search next successful for text: " + lastSearchText);
        } else if (result == 1) {
            logMessage("No more matches found for text: " + lastSearchText);
        } else {
            logMessage("Search next failed with error: " + std::to_string(result));
        }
    }

    void findPrevious() {
        if (lastSearchText.empty()) {
            logMessage("No previous search text, opening search dialog");
            showSearchDialog();
            return;
        }
        VTDWORD direction = lastSearchForward ? SCCVW_SEARCHBACK : SCCVW_SEARCHSAME;
        VTDWORD result = XsccViewerAcceptMessage(viewerWidgetHandle, SCCVW_SEARCHNEXT, reinterpret_cast<VTSYSVAL>(direction), 0);
        if (result == 0) {
            logMessage("Search previous successful for text: " + lastSearchText);
        } else if (result == 1) {
            logMessage("No more matches found for text: " + lastSearchText);
        } else {
            logMessage("Search previous failed with error: " + std::to_string(result));
        }
    }

    static void sccCallback(Widget widget, XtPointer clientData, XtPointer callData) {
        ViewerWidget* self = static_cast<ViewerWidget*>(clientData);
        SccViewerCallbackStruct* cb = (SccViewerCallbackStruct*)callData;
        std::string message = explainMessage(cb);
        if (message.empty()) {
            message = std::to_string(cb->dwMessage);
        }

        if (cb->reason == SCCVW_KEYDOWN) {
            XKeyEvent* keyEvent = (XKeyEvent*)cb->lParam;
            KeySym keySym = XLookupKeysym(keyEvent, 0);
            unsigned int state = keyEvent->state;
            logMessage("Key pressed, keySym: " + std::to_string(keySym) + ", state: " + std::to_string(state));

            bool ctrlPressed = state & ControlMask;
            bool shiftPressed = state & ShiftMask;

            if (ctrlPressed && (keySym == XK_F || keySym == XK_f)) {
                self->showSearchDialog();
                logMessage("Processed Ctrl+F, opening search dialog");
                return;
            }
            if (!shiftPressed && keySym == XK_F3) {
                self->findNext();
                logMessage("Processed F3, searching next");
                return;
            }
            if (shiftPressed && keySym == XK_F3) {
                self->findPrevious();
                logMessage("Processed Shift+F3, searching previous");
                return;
            }
            if (ctrlPressed && (keySym == XK_A || keySym == XK_a)) {
                XsccViewerAcceptMessage(self->viewerWidgetHandle, SCCVW_SELECTALL, 0, 0);
            }
            if (ctrlPressed && (keySym == XK_C || keySym == XK_c)) {
                VTDWORD copyResult = XsccViewerAcceptMessage(self->viewerWidgetHandle, SCCVW_COPYTOCLIP, 0, 0);
                if (copyResult == 0) {
                    logMessage("SCCVW_COPYTOCLIP succeeded");
                    Atom clipboard = XInternAtom(self->displayHandle, "CLIPBOARD", False);
                    Window owner = XGetSelectionOwner(self->displayHandle, clipboard);
                    logMessage("Clipboard owner: " + std::to_string(owner) + ", viewer window: " + std::to_string(XtWindow(self->viewerWidgetHandle)));
                } else {
                    logMessage("SCCVW_COPYTOCLIP failed with error: " + std::to_string(copyResult));
                }
            }
            if (ctrlPressed && (keySym == XK_Q || keySym == XK_q)) {
                // XsccViewerAcceptMessage(self->viewerWidgetHandle, SCCVW_CLOSEFILE, 0, 0);
                // exit(1);
            }

        }

        logMessage("Callback: " + getReasonString(cb->reason) + ", message=" + message);
    }

    static void idleTimerCallback(XtPointer clientData, XtIntervalId* /*timerId*/) {
        ViewerWidget* self = static_cast<ViewerWidget*>(clientData);
        self->sendIdle();
        XtAppAddTimeOut(self->appContext, 100, idleTimerCallback, clientData);
    }

    static void x11EventTimerCallback(XtPointer clientData, XtIntervalId* /*timerId*/) {
        ViewerWidget* self = static_cast<ViewerWidget*>(clientData);
        self->processX11Events();
        XtAppAddTimeOut(self->appContext, 10, x11EventTimerCallback, clientData);
    }

    void sendIdle() {
        XsccViewerAcceptMessage(viewerWidgetHandle, SCCVW_IDLE, 0, 0);
    }

    void openFile(const std::string& filePath) {
        XsccViewerAcceptMessage(viewerWidgetHandle, SCCVW_CLOSEFILE, 0, 0);
        auto start = std::chrono::high_resolution_clock::now();
        SCCVWVIEWFILE40 sccFile = {};
        sccFile.dwSize = sizeof(SCCVWVIEWFILE40);
        sccFile.dwSpecType = IOTYPE_UNIXPATH;
        sccFile.pSpec = const_cast<char*>(filePath.c_str());
        sccFile.dwViewAs = 0;
        sccFile.bUseDisplayName = FALSE;
        sccFile.bDeleteOnClose = FALSE;
        sccFile.dwFlags = 0;
        XsccViewerAcceptMessage(viewerWidgetHandle, SCCVW_VIEWFILE, 0, (VTSYSVAL)&sccFile);
        logMessage("Opened file: " + filePath);
        auto end = std::chrono::high_resolution_clock::now();
        logMessage("Opened file " + filePath + " in " +
            std::to_string(std::chrono::duration_cast<std::chrono::microseconds>(end - start).count()) +
            " microseconds");
    }

    void startSocketServer() {
        serverSocket = socket(AF_UNIX, SOCK_STREAM, 0);
        if (serverSocket < 0) {
            logMessage("Failed to create socket: " + std::string(strerror(errno)));
            return;
        }

        struct sockaddr_un addr;
        addr.sun_family = AF_UNIX;
        strncpy(addr.sun_path, socketPath.c_str(), sizeof(addr.sun_path) - 1);
        addr.sun_path[sizeof(addr.sun_path) - 1] = '\0';
        unlink(addr.sun_path);
        if (bind(serverSocket, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
            logMessage("Failed to bind socket: " + std::string(strerror(errno)));
            ::close(serverSocket);
            serverSocket = -1;
            return;
        }

        int opt = 1;
        setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

        if (listen(serverSocket, 1) < 0) {
            logMessage("Failed to listen on socket: " + std::string(strerror(errno)));
            ::close(serverSocket);
            serverSocket = -1;
            return;
        }

        logMessage("Socket server started at " + socketPath);
    }

    void processX11Events() {
        if (!displayHandle || !appContext) return;

        while (XtAppPending(appContext)) {
            XtAppProcessEvent(appContext, XtIMAll);
        }

        static int clientSocket = -1;
        if (serverSocket >= 0) {
            fd_set readFds;
            struct timeval tv = {0, 0};
            FD_ZERO(&readFds);
            FD_SET(serverSocket, &readFds);
            if (clientSocket >= 0) {
                FD_SET(clientSocket, &readFds);
            }

            int maxFd = std::max(serverSocket, clientSocket) + 1;
            if (select(maxFd, &readFds, NULL, NULL, &tv) > 0) {
                if (FD_ISSET(serverSocket, &readFds)) {
                    logMessage("Socket data available, accepting connection");
                    clientSocket = accept(serverSocket, NULL, NULL);
                    if (clientSocket < 0) {
                        logMessage("Accept error: " + std::string(strerror(errno)));
                    }
                }
                if (clientSocket >= 0 && FD_ISSET(clientSocket, &readFds)) {
                    char buffer[512];
                    int bytes = read(clientSocket, buffer, sizeof(buffer) - 1);
                    if (bytes > 0) {
                        buffer[bytes] = '\0';
                        std::string command(buffer);
                        logMessage("Received command: " + command);
                        if (command.find("OPEN_FILE") == 0) {
                            openFile(command.substr(10));
                        } else {
                            logMessage("Invalid command received: " + command);
                        }
                    } else if (bytes == 0) {
                        logMessage("Client disconnected");
                        ::close(clientSocket);
                        clientSocket = -1;
                    } else {
                        logMessage("Read error: " + std::string(strerror(errno)));
                        ::close(clientSocket);
                        clientSocket = -1;
                    }
                }
            }
        }
    }
};

int main(int argc, char* argv[]) {
    std::vector<std::string> args(argv, argv + argc);
    std::string fileName;
    unsigned long reparentId = 0;
    std::string socketPath = "/tmp/viewer_socket";
    int width = 800, height = 600;

    std::ostringstream argsLog;
    for (const auto& arg : args) {
        argsLog << arg << " ";
    }
    logMessage("Received arguments: " + argsLog.str());

    for (size_t i = 1; i < args.size(); ++i) {
        std::string arg = args[i];
        if (arg == "--reparent" && i + 1 < args.size()) {
            reparentId = std::stoul(args[++i]);
        } else if (arg == "--socket" && i + 1 < args.size()) {
            socketPath = args[++i];
        } else if (arg == "--width" && i + 1 < args.size()) {
            width = std::stoi(args[++i]);
        } else if (arg == "--height" && i + 1 < args.size()) {
            height = std::stoi(args[++i]);
        } else if (arg.find("--") != 0) {
            fileName = arg;
        }
    }

    logMessage("Parsed: filename=" + fileName +
               ", reparent_id=" + std::to_string(reparentId) +
               ", socket_path=" + socketPath +
               ", width=" + std::to_string(width) +
               ", height=" + std::to_string(height));

    if (fileName.empty()) {
        logMessage("No file specified, exiting");
        return 1;
    }

    ViewerWidget viewer(fileName, reparentId, socketPath, width, height);
    XtAppMainLoop(viewer.appContext);
    return 0;
}