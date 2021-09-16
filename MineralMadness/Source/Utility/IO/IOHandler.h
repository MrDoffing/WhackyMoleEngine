#pragma once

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

	XMINT2 m_mouseMovement; // current frame movement
	XMINT2 m_mouseMovementEventAccumulation; // temporary variable for accumulating mouse movement events

	void enableImguiInput();
	void disableImguiInput();

	static bool imguiBlockMouse();
	static bool imguiBlockKeyboard();

	IO();

public:
	enum MouseButton { LEFT, MIDDLE, RIGHT, BUTTON1, BUTTON2 };

	static IO* get();

	bool handleWindowEvent(UINT message, WPARAM wParam, LPARAM lParam);

	// Handle mouse related events
	void event_mouseInput(RAWMOUSE mouse_event);
	// Reset accumulated events
	void event_frameReset();

	void initilize(HWND hwnd);
	void update();

	// Returns true once when key is pressed
	static bool keyPressed(Keyboard::Keys key);
	// Returns true once when key is released
	static bool keyReleased(Keyboard::Keys key);
	// Returns true continously while key is pressed
	static bool keyDown(Keyboard::Keys key);
	// Returns true continously while key is not pressed
	static bool keyUp(Keyboard::Keys key);

	// Returns true once when button is pressed
	static bool mousePressed(MouseButton btn);
	// Returns true once when button is released
	static bool mouseReleased(MouseButton btn);
	// Returns true continously while button is pressed
	static bool mouseDown(MouseButton btn);
	// Returns true continously while button is not pressed
	static bool mouseUp(MouseButton btn);

	static int scrollWheel();

	static XMINT2 mouseMovement();

	// Checks if any keyboard key is pressed and returns the first one it finds.
	static Keyboard::Keys checkKeyPress();
	// Checks if any mouse button is pressed and returns the first one it finds.
	static IO::MouseButton checkMousePress();

	const Mouse::Mode getMouseMode();
	void setMouseModeRelative();
	void setMouseModeAbsolute();
};