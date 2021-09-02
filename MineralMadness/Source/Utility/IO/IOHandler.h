#pragma once
#include <iostream>
#include <Windows.h>
#include "_DX11.h"
#include "_SimpleMath.h"
#include <Keyboard.h>
#include <Mouse.h>
#include "_ImGui.h"

using namespace std;

class IO
{
public:
	enum MouseButton { LEFT, MIDDLE, RIGHT };
private:
	static IO m_this;

	unique_ptr<Keyboard> m_keyboard;
	unique_ptr<Mouse> m_mouse;

	Keyboard::State m_keyboard_state;
	Mouse::State m_mouse_state;
	Mouse::Mode m_mouse_mode;

	Keyboard::KeyboardStateTracker m_keyboard_tracker;
	Mouse::ButtonStateTracker m_mouse_tracker;

	XMINT2 m_mouseMovement;

	static bool imguiBlockMouse();
	static bool imguiBlockKeyboard();

	IO();
public:
	static IO* get();

	bool handleWindowEvent(UINT message,  WPARAM wParam, LPARAM lParam);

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