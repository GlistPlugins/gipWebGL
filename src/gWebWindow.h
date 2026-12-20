/*
 * gWebWindow.h
 *
 * The window backend for web builds. GLFW covers the canvas and its keyboard
 * and mouse input under Emscripten, so this only adds what the browser reports
 * on its own: canvas sizing, multi touch and device orientation.
 */

#ifndef GWEBWINDOW_H_
#define GWEBWINDOW_H_

#include "gGLFWWindow.h"

class gWebWindow : public gGLFWWindow {
public:
	void initialize(int width, int height, int windowMode, bool isResizable) override;

protected:
	// With this hint on, Emscripten's GLFW pins the canvas CSS size to the
	// framebuffer size and stops mapping mouse coordinates through the CSS
	// scale, which fights the page sizing the canvas to fill the viewport.
	bool scalesToMonitor() const override { return false; }
};

#endif /* GWEBWINDOW_H_ */
