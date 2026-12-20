/*
 * gWebWindow.cpp
 */

#include "gWebWindow.h"

#include <emscripten/html5.h>

// Emscripten's GLFW layer only maps the primary touch to mouse events, so
// multi-touch is forwarded here as engine touch events, matching the contract
// the Android backend uses (POINTER_DOWN/UP for fingers after the first, one
// event per changed touch, raw framebuffer coordinates).
static EM_BOOL onBrowserTouch(int eventType, const EmscriptenTouchEvent* event, void* userData) {
	auto handle = static_cast<gGLFWWindow*>(userData);
	if (event->numTouches <= 0) return EM_TRUE;

	// Touch coordinates arrive in CSS pixels; the framebuffer runs at CSS size
	// times the device pixel ratio, so scale them into framebuffer space.
	double cssw = 0.0, cssh = 0.0;
	emscripten_get_element_css_size("#canvas", &cssw, &cssh);
	float touchscale = cssw > 0.0 ? (float)handle->getWidth() / (float)cssw : 1.0f;

	TouchInput inputs[32];
	int count = event->numTouches < 32 ? event->numTouches : 32;
	for (int i = 0; i < count; i++) {
		inputs[i].type = INPUTTYPE_FINGER;
		inputs[i].fingerid = (int)event->touches[i].identifier;
		inputs[i].pointerindex = i;
		inputs[i].x = (int)(event->touches[i].targetX * touchscale);
		inputs[i].y = (int)(event->touches[i].targetY * touchscale);
	}

	for (int i = 0; i < count; i++) {
		if (!event->touches[i].isChanged) continue;
		ActionType action;
		if (eventType == EMSCRIPTEN_EVENT_TOUCHSTART) {
			action = count == 1 ? ACTIONTYPE_DOWN : ACTIONTYPE_POINTER_DOWN;
		} else if (eventType == EMSCRIPTEN_EVENT_TOUCHMOVE) {
			action = ACTIONTYPE_MOVE;
		} else {
			// touchend and touchcancel both release the finger
			action = count == 1 ? ACTIONTYPE_UP : ACTIONTYPE_POINTER_UP;
		}
		gTouchEvent touchevent{count, inputs, i, action};
		handle->callEvent(touchevent);
	}
	return EM_TRUE;
}

// Keeps the GLFW window (and so the framebuffer resolution) in sync with the
// canvas CSS size, which the page styles to fill the browser viewport.
static EM_BOOL onBrowserResize(int eventType, const EmscriptenUiEvent* event, void* userData) {
	auto handle = static_cast<gGLFWWindow*>(userData);
	double cssw, cssh;
	emscripten_get_element_css_size("#canvas", &cssw, &cssh);
	// Render at the display's native density; without this, HiDPI phones get a
	// low resolution framebuffer upscaled by the browser and text goes blurry.
	double dpr = emscripten_get_device_pixel_ratio();
	if (dpr < 1.0) dpr = 1.0;
	if (dpr > 3.0) dpr = 3.0;
	if (cssw > 0 && cssh > 0) {
		handle->setWindowSize((int)(cssw * dpr), (int)(cssh * dpr));
	}
	return EM_TRUE;
}

static DeviceOrientation toDeviceOrientation(int orientationIndex) {
	switch (orientationIndex) {
	case EMSCRIPTEN_ORIENTATION_PORTRAIT_PRIMARY: return DEVICEORIENTATION_PORTRAIT;
	case EMSCRIPTEN_ORIENTATION_PORTRAIT_SECONDARY: return DEVICEORIENTATION_REVERSE_PORTRAIT;
	case EMSCRIPTEN_ORIENTATION_LANDSCAPE_PRIMARY: return DEVICEORIENTATION_LANDSCAPE;
	case EMSCRIPTEN_ORIENTATION_LANDSCAPE_SECONDARY: return DEVICEORIENTATION_REVERSE_LANDSCAPE;
	default: return DEVICEORIENTATION_UNSPECIFIED;
	}
}

static EM_BOOL onBrowserOrientationChange(int eventType, const EmscriptenOrientationChangeEvent* event, void* userData) {
	auto handle = static_cast<gGLFWWindow*>(userData);
	DeviceOrientation orientation = toDeviceOrientation(event->orientationIndex);
	if (orientation != DEVICEORIENTATION_UNSPECIFIED) {
		gDeviceOrientationChangedEvent orientationevent{orientation};
		handle->callEvent(orientationevent);
	}
	return EM_TRUE;
}

void gWebWindow::initialize(int width, int height, int windowMode, bool isResizable) {
	gGLFWWindow::initialize(width, height, windowMode, isResizable);

	// Adopt the canvas CSS size and follow browser resizes from now on.
	onBrowserResize(0, nullptr, this);
	emscripten_set_resize_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, this, EM_FALSE, onBrowserResize);
	emscripten_set_touchstart_callback("#canvas", this, EM_FALSE, onBrowserTouch);
	emscripten_set_touchend_callback("#canvas", this, EM_FALSE, onBrowserTouch);
	emscripten_set_touchmove_callback("#canvas", this, EM_FALSE, onBrowserTouch);
	emscripten_set_touchcancel_callback("#canvas", this, EM_FALSE, onBrowserTouch);

	// Desktop browsers report no orientation, the callback simply never fires.
	EmscriptenOrientationChangeEvent orientation;
	if (emscripten_get_orientation_status(&orientation) == EMSCRIPTEN_RESULT_SUCCESS) {
		onBrowserOrientationChange(0, &orientation, this);
	}
	emscripten_set_orientationchange_callback(this, EM_FALSE, onBrowserOrientationChange);
}
