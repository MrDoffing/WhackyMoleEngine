#pragma once

class IO
{
public:
	enum MouseButton { LEFT, MIDDLE, RIGHT, BUTTON1, BUTTON2, MouseButtonCount };

private:
	static IO m_this;

	std::unique_ptr<DirectX::Keyboard> m_keyboard;
	std::unique_ptr<DirectX::Mouse> m_mouse;

	DirectX::Keyboard::State m_keyboardState;
	DirectX::Mouse::State m_mouseState;
	DirectX::Mouse::Mode m_mouseMode;

	DirectX::Keyboard::KeyboardStateTracker m_keyboardTracker;
	DirectX::Mouse::ButtonStateTracker m_mouseTracker;

	DirectX::XMINT2 m_mouseMovement; // current frame movement
	DirectX::XMINT2 m_mouseMovementEventAccumulation; // temporary variable for accumulating mouse movement events
	DirectX::XMINT2 m_mouseCoordinates;	// mouse position based on window size

	int m_scrollValue = 0; // keeps track of scroll wheel value and is used to calculate scroll wheel delta for frame
	int m_scrollDelta = 0;

	float m_mouseSensitivity = 1.0f;

	bool m_showMouse = false;

	// Double-click tracking
	static constexpr double DOUBLE_CLICK_TIME = 0.5;
	static constexpr int DOUBLE_CLICK_DISTANCE = 5;
	double m_lastClickTime[MouseButtonCount] = { 0.0, 0.0, 0.0, 0.0, 0.0 };
	DirectX::XMINT2 m_lastClickPosition[MouseButtonCount];
	bool m_doubleClickDetected[MouseButtonCount] = { false, false, false, false, false };
	double m_currentTime = 0.0;

	void enableImguiInput();
	void disableImguiInput();
	void handleClickDetection(MouseButton btn);

	static bool imguiBlockMouse();
	static bool imguiBlockKeyboard();

	IO();

public:
	static IO* get();

	bool handleWindowEvent(UINT message, WPARAM wParam, LPARAM lParam);

	// Handle mouse related events
	void event_mouseInput(RAWMOUSE mouse_event);
	// Reset accumulated events
	void event_frameReset();

	void initialize(HWND hwnd);
	void update();

	// Returns true once when key is pressed
	static bool keyPressed(DirectX::Keyboard::Keys key);
	// Returns true once when key is released
	static bool keyReleased(DirectX::Keyboard::Keys key);
	// Returns true continously while key is pressed
	static bool keyDown(DirectX::Keyboard::Keys key);
	// Returns true continously while key is not pressed
	static bool keyUp(DirectX::Keyboard::Keys key);

	// Returns true once when button is pressed
	static bool mousePressed(MouseButton btn);
	// Returns true once when button is released
	static bool mouseReleased(MouseButton btn);
	// Returns true continously while button is pressed
	static bool mouseDown(MouseButton btn);
	// Returns true continously while button is not pressed
	static bool mouseUp(MouseButton btn);

	// Returns true once when button is double-clicked
	static bool mouseDoubleClicked(MouseButton btn);

	static int scrollWheel();
	static int scrollWheelDelta();

	static DirectX::XMINT2 getMouseMovement();
	static DirectX::XMINT2 getMouseCoordinates();

	// Checks if any keyboard key is pressed and returns the first one it finds.
	static DirectX::Keyboard::Keys checkKeyPress();
	// Checks if any mouse button is pressed and returns the first one it finds.
	static IO::MouseButton checkMousePress();

	const DirectX::Mouse::Mode getMouseMode();
	void setMouseModeRelative();
	void setMouseModeAbsolute();
	void setShowMouse(bool state);

	float getMouseSensitivity();
	void setMouseSensitivity(float value);

	// Returns integer digit of pressed key.
	// Works with D0 to D9 and NumPad0 to NumPad9.
	// Return -1 if key is out of range.
	static int getKeyAsInteger(DirectX::Keyboard::Keys key);
};