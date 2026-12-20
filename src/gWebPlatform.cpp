/*
 * gWebPlatform.cpp
 */

#include "gWebPlatform.h"

#include "gWebWindow.h"

// Registers itself with the engine on construction, see gBasePlatform. This
// file is listed in PLUGIN_EXECUTABLE_SRCS so it is compiled into the executable,
// where the linker cannot drop it for being unreferenced.
static gWebPlatform platform;

gBaseWindow* gWebPlatform::createWindow() {
	return new gWebWindow();
}
