CXX 					= g++

VIEWER_HEADERS 			= /lib/doublecmd/plugins/viewer_sdk/sdk/common
VIEWER_REDIST 			= /lib/doublecmd/plugins/viewer_sdk/redist
DOUBLECMD_PLUGIN_SDK 	= /usr/lib/doublecmd/plugins/sdk

VIEWER_CXXFLAGS 		= -m32 -Wall 
VIEWER_INCLUDES 		= -I${VIEWER_HEADERS} -I/usr/lib/X11 -I/usr/include/Xm
VIEWER_LIBS 			= -lX11 -lXm -lXt -L${VIEWER_REDIST} -lsc_vw

PLUGIN_CXXFLAGS 		= -Wall -fPIC -shared -Wl,--no-as-needed $(shell pkg-config --cflags Qt6Core Qt6Widgets Qt6Gui Qt6Network)
PLUGIN_INCLUDES 		= -I${DOUBLECMD_PLUGIN_SDK} -I/usr/lib/X11 -I/usr/include/Xm
PLUGIN_LIBS				= $(shell pkg-config --libs Qt6Core Qt6Widgets Qt6Gui Qt6Network) -lX11

PLUGIN_NAME 			= "oitv_viewer_qt.wlx"
PLUGIN_DETECT_STRING 	= EXT=\"*\"

all: viewer plugin

viewer:
	$(CXX) viewer.cpp -o ./viewer $(VIEWER_CXXFLAGS) $(VIEWER_INCLUDES) $(VIEWER_LIBS)

plugin: 
	$(CXX) plugin.cpp -o ./${PLUGIN_NAME} $(PLUGIN_CXXFLAGS) $(PLUGIN_CXXFLAGS) $(PLUGIN_INCLUDES) $(PLUGIN_LIBS) -D'PLUGNAME="{$PLUGIN_NAME}"' -D'DETECT_STRING="$(PLUGIN_DETECT_STRING)"'

clean:
	rm -f *.o viewer *.wlx
