#pragma once
#include "Events.h"

class IO 
{
public:
	enum MouseButton 
	{ 
		LEFT, 
		MIDDLE, 
		RIGHT 
	};

private:
	static IO m_this;

	std::unique_ptr<DirectX::Keyboard> m_keyboard;
	std::unique_ptr<DirectX::Mouse> m_mouse;

	DirectX::Keyboard::State m_keyboard_state;
	DirectX::Mouse::State m_mouse_state;
	DirectX::Mouse::Mode m_mouse_mode;

	DirectX::Keyboard::KeyboardStateTracker m_keyboard_tracker;
	DirectX::Mouse::ButtonStateTracker m_mouse_tracker;

	DirectX::XMINT2 m_mouseMovement;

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

	static bool keyPressed(DirectX::Keyboard::Keys key);
	static bool keyReleased(DirectX::Keyboard::Keys key);
	static bool keyDown(DirectX::Keyboard::Keys key);
	static bool keyUp(DirectX::Keyboard::Keys key);

	static bool mousePressed(MouseButton btn);
	static bool mouseReleased(MouseButton btn);
	static bool mouseDown(MouseButton btn);
	static bool mouseUp(MouseButton btn);

	static int scrollWheel();

	static DirectX::XMINT2 mouseMovement();

	const DirectX::Mouse::Mode getMouseMode();
	void setMouseModeRelative();
	void setMouseModeAbsolute();
};