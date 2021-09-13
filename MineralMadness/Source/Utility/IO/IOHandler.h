#pragma once
#include <iostream>
#include "_DX11.h"
#include "_SimpleMath.h"
#include <Keyboard.h>
#include <Mouse.h>

using namespace std;

class IO
{
private:
	static IO m_this;

	unique_ptr<Keyboard> m_keyboard;
	unique_ptr<Mouse> m_mouse;

	Keyboard::State m_keyboardState;
	Mouse::State m_mouseState;
	Mouse::Mode m_mouseMode;

	Keyboard::KeyboardStateTracker m_keyboardTracker;
	Mouse::ButtonStateTracker m_mouseTracker;

	XMINT2 m_mouseMovement;

	IO();
public:
	enum MouseButton { LEFT, MIDDLE, RIGHT };

	static IO* get();

	bool handleWindowEvent(UINT message, WPARAM wParam, LPARAM lParam);

	/* Handle mouse related events (currently only mouse movement) */
	void event_mouseInput(RAWMOUSE mouse_event);
	/* Reset accumulated events */
	void event_frameReset();

	void initilize(HWND hwnd);

	void update();

	static bool keyPressed(Keyboard::Keys key);
	static bool keyReleased(Keyboard::Keys key);
	static bool keyDown(Keyboard::Keys key);
	static bool keyUp(Keyboard::Keys key);

	static bool mousePressed(MouseButton btn);
	static bool mouseReleased(MouseButton btn);
	static bool mouseDown(MouseButton btn);
	static bool mouseUp(MouseButton btn);

	static int scrollWheel();

	static XMINT2 mouseMovement();

	const Mouse::Mode getMouseMode();
	void setMouseModeRelative();
	void setMouseModeAbsolute();
};