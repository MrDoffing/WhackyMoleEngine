#include "pch.h"
#include "IOHandler.h"
#include "ErrorLogger.h"
#include "Graphics.h"
#include "Controls.h"
#include <chrono>

IO IO::m_this;

IO* IO::get()
{
	return &m_this;
}

bool IO::handleWindowEvent(UINT message, WPARAM wParam, LPARAM lParam)
{
	bool handled = true;
	switch (message)
	{
	case WM_ACTIVATEAPP:
		if (!imguiBlockKeyboard())
			DirectX::Keyboard::ProcessMessage(message, wParam, lParam);
		if (!imguiBlockMouse())
			DirectX::Mouse::ProcessMessage(message, wParam, lParam);
		break;

	case WM_MOUSEMOVE:
		m_mouseCoordinates.x = GET_X_LPARAM(lParam);
		m_mouseCoordinates.y = GET_Y_LPARAM(lParam);
	case WM_LBUTTONDOWN:
	case WM_LBUTTONUP:
	case WM_RBUTTONDOWN:
	case WM_RBUTTONUP:
	case WM_MBUTTONDOWN:
	case WM_MBUTTONUP:
	case WM_MOUSEWHEEL:
	case WM_XBUTTONDOWN:
	case WM_XBUTTONUP:
	case WM_MOUSEHOVER:
		if (!imguiBlockMouse())
		{
			DirectX::Mouse::ProcessMessage(message, wParam, lParam);
			m_mouse.get()->SetVisible(m_showMouse);
		}
		else
			m_mouse.get()->SetVisible(true);
		break;

	// Handle double-click messages
	case WM_LBUTTONDBLCLK:
	case WM_RBUTTONDBLCLK:
	case WM_MBUTTONDBLCLK:
	case WM_XBUTTONDBLCLK:
		if (!imguiBlockMouse())
		{
			DirectX::Mouse::ProcessMessage(message, wParam, lParam);
			m_mouse.get()->SetVisible(m_showMouse);
			
			// Handle double-click detection
			MouseButton btn = LEFT;
			if (message == WM_RBUTTONDBLCLK) btn = RIGHT;
			else if (message == WM_MBUTTONDBLCLK) btn = MIDDLE;
			else if (message == WM_XBUTTONDBLCLK) 
			{
				btn = (GET_XBUTTON_WPARAM(wParam) == XBUTTON1) ? BUTTON1 : BUTTON2;
			}
			
			// Mark double-click as detected
			m_doubleClickDetected[btn] = true;
		}
		else
			m_mouse.get()->SetVisible(true);
		break;

	case WM_KEYDOWN:
	case WM_SYSKEYDOWN:
	case WM_KEYUP:
	case WM_SYSKEYUP:
		if (!imguiBlockKeyboard())
			DirectX::Keyboard::ProcessMessage(message, wParam, lParam);
		// Manual Alt+Enter
		if (message == WM_SYSKEYDOWN)
		{
			if (wParam == VK_RETURN && (lParam & 0x60000000) == 0x20000000)
			{
				// Implements the classic ALT+ENTER fullscreen toggle
				WinAltEnterEvent ev;
				ev.dispatch();
			}
		}
		break;

	case WM_INPUT:
	{
		UINT dwSize = sizeof(RAWINPUT);
		static BYTE lpb[sizeof(RAWINPUT)];

		GetRawInputData((HRAWINPUT)lParam, RID_INPUT, lpb, &dwSize, sizeof(RAWINPUTHEADER));

		RAWINPUT* raw = (RAWINPUT*)lpb;

		if (raw->header.dwType == RIM_TYPEMOUSE)
		{
			int xPosRelative = raw->data.mouse.lLastX;
			int yPosRelative = raw->data.mouse.lLastY;
			IO::get()->event_mouseInput(raw->data.mouse);
		}
		break;
	}
	default:
		handled = false;
		break;
	}
	return handled;
}

void IO::event_mouseInput(RAWMOUSE mouse_event)
{
	m_mouseMovementEventAccumulation = DirectX::XMINT2(m_mouseMovementEventAccumulation.x + mouse_event.lLastX, m_mouseMovementEventAccumulation.y + mouse_event.lLastY);
}

void IO::event_frameReset()
{
	m_mouseMovement = m_mouseMovementEventAccumulation;
	m_mouseMovementEventAccumulation = DirectX::XMINT2();
}

void IO::initilize(HWND hwnd)
{
	//key board
	m_keyboard = std::make_unique<DirectX::Keyboard>(DirectX::Keyboard());

	// mouse
	m_mouse = std::make_unique<DirectX::Mouse>(DirectX::Mouse());
	m_mouse->SetWindow(hwnd);
}

void IO::update()
{
	event_frameReset(); // reset accumulation of input events

	m_keyboardState = m_keyboard->GetState();
	m_mouseState = m_mouse->GetState();

	m_keyboardTracker.Update(m_keyboardState);
	m_mouseTracker.Update(m_mouseState);

	int currentScrollValue = scrollWheel();
	m_scrollDelta = currentScrollValue - m_scrollValue;
	m_scrollValue = currentScrollValue;

	// Update current time for double-click detection
	auto now = std::chrono::high_resolution_clock::now();
	auto duration = now.time_since_epoch();
	m_currentTime = std::chrono::duration<double>(duration).count();

	// Handle single-click detection for double-click logic
	if (mousePressed(LEFT))
	{
		handleClickDetection(LEFT);
	}
	if (mousePressed(RIGHT))
	{
		handleClickDetection(RIGHT);
	}
	if (mousePressed(MIDDLE))
	{
		handleClickDetection(MIDDLE);
	}
	if (mousePressed(BUTTON1))
	{
		handleClickDetection(BUTTON1);
	}
	if (mousePressed(BUTTON2))
	{
		handleClickDetection(BUTTON2);
	}

	if (m_mouseTracker.leftButton == DirectX::Mouse::ButtonStateTracker::PRESSED || m_mouseTracker.rightButton == DirectX::Mouse::ButtonStateTracker::PRESSED)
		Controls::setUsingGamePad(false);
}

void IO::handleClickDetection(MouseButton btn)
{
	int btnIndex = static_cast<int>(btn);
	
	// Check if this is a potential double-click
	if (m_currentTime - m_lastClickTime[btnIndex] <= DOUBLE_CLICK_TIME)
	{
		// Check if mouse position is within double-click distance
		int distanceX = abs(m_mouseCoordinates.x - m_lastClickPosition[btnIndex].x);
		int distanceY = abs(m_mouseCoordinates.y - m_lastClickPosition[btnIndex].y);
		
		if (distanceX <= DOUBLE_CLICK_DISTANCE && distanceY <= DOUBLE_CLICK_DISTANCE)
		{
			// This is a double-click
			m_doubleClickDetected[btnIndex] = true;
		}
	}
	
	// Update last click time and position
	m_lastClickTime[btnIndex] = m_currentTime;
	m_lastClickPosition[btnIndex] = m_mouseCoordinates;
}

bool IO::keyPressed(DirectX::Keyboard::Keys key)
{
	return IO::get()->m_keyboardTracker.IsKeyPressed(key);
}

bool IO::keyReleased(DirectX::Keyboard::Keys key)
{
	return IO::get()->m_keyboardTracker.IsKeyReleased(key);
}

bool IO::keyDown(DirectX::Keyboard::Keys key)
{
	return IO::get()->m_keyboardState.IsKeyDown(key);
}

bool IO::keyUp(DirectX::Keyboard::Keys key)
{
	return IO::get()->m_keyboardState.IsKeyUp(key);
}

bool IO::mousePressed(MouseButton btn)
{
	IO* io = IO::get();
	DirectX::Mouse::ButtonStateTracker::ButtonState state;
	switch (btn)
	{
	case LEFT:
		state = io->m_mouseTracker.leftButton;
		break;
	case RIGHT:
		state = io->m_mouseTracker.rightButton;
		break;
	case MIDDLE:
		state = io->m_mouseTracker.middleButton;
		break;
	case BUTTON1:
		state = io->m_mouseTracker.xButton1;
		break;
	case BUTTON2:
		state = io->m_mouseTracker.xButton2;
		break;
	default:
		return false;
	}
	return state == DirectX::Mouse::ButtonStateTracker::PRESSED;
}

bool IO::mouseReleased(MouseButton btn)
{
	IO* io = IO::get();
	DirectX::Mouse::ButtonStateTracker::ButtonState state;
	switch (btn)
	{
	case LEFT:
		state = io->m_mouseTracker.leftButton;
		break;
	case RIGHT:
		state = io->m_mouseTracker.rightButton;
		break;
	case MIDDLE:
		state = io->m_mouseTracker.middleButton;
		break;
	case BUTTON1:
		state = io->m_mouseTracker.xButton1;
		break;
	case BUTTON2:
		state = io->m_mouseTracker.xButton2;
		break;
	default:
		return false;
	}
	return state == DirectX::Mouse::ButtonStateTracker::RELEASED;
}

bool IO::mouseDown(MouseButton btn)
{
	IO* io = IO::get();
	DirectX::Mouse::ButtonStateTracker::ButtonState state;
	switch (btn)
	{
	case LEFT:
		state = io->m_mouseTracker.leftButton;
		break;
	case RIGHT:
		state = io->m_mouseTracker.rightButton;
		break;
	case MIDDLE:
		state = io->m_mouseTracker.middleButton;
		break;
	case BUTTON1:
		state = io->m_mouseTracker.xButton1;
		break;
	case BUTTON2:
		state = io->m_mouseTracker.xButton2;
		break;
	default:
		return false;
	}
	return state == DirectX::Mouse::ButtonStateTracker::HELD;
}

bool IO::mouseUp(MouseButton btn)
{
	IO* io = IO::get();
	DirectX::Mouse::ButtonStateTracker::ButtonState state;
	switch (btn)
	{
	case LEFT:
		state = io->m_mouseTracker.leftButton;
		break;
	case RIGHT:
		state = io->m_mouseTracker.rightButton;
		break;
	case MIDDLE:
		state = io->m_mouseTracker.middleButton;
		break;
	case BUTTON1:
		state = io->m_mouseTracker.xButton1;
		break;
	case BUTTON2:
		state = io->m_mouseTracker.xButton2;
		break;
	default:
		return false;
	}
	return state == DirectX::Mouse::ButtonStateTracker::UP;
}

bool IO::mouseDoubleClicked(MouseButton btn)
{
	IO* io = IO::get();
	bool detected = io->m_doubleClickDetected[btn];
	io->m_doubleClickDetected[btn] = false; // Reset after reading
	return detected;
}

int IO::scrollWheel()
{
	return IO::get()->m_mouseState.scrollWheelValue;
}

int IO::scrollWheelDelta()
{
	return IO::get()->m_scrollDelta;
}

DirectX::XMINT2 IO::getMouseMovement()
{
	return IO::get()->m_mouseMovement;
}

DirectX::XMINT2 IO::getMouseCoordinates()
{
	return IO::get()->m_mouseCoordinates;
}

DirectX::Keyboard::Keys IO::checkKeyPress()
{
	// Go through each of the keys and see if any are pressed
	for (unsigned char i = 1; i < 0xff; i++)
	{
		// Return whenever a pressed key is found.
		if (m_this.keyPressed(DirectX::Keyboard::Keys(i)))
		{
			return DirectX::Keyboard::Keys(i);
		}
	}
	return DirectX::Keyboard::Keys(-1);
}

IO::MouseButton IO::checkMousePress()
{
	// Go through each of the mouse buttons and see if any are pressed
	for (int i = 0; i <= 4; i++)
	{
		if (m_this.mousePressed(IO::MouseButton(i)))
		{
			return IO::MouseButton(i);
		}
	}
	return IO::MouseButton(-1);
}

const DirectX::Mouse::Mode IO::getMouseMode()
{
	return m_mouseMode;
}

void IO::setMouseModeRelative()
{
	disableImguiInput();
	m_mouseMode = DirectX::Mouse::MODE_RELATIVE;
	m_mouse.get()->SetMode(DirectX::Mouse::MODE_RELATIVE);
}

void IO::setMouseModeAbsolute()
{
	enableImguiInput();
	m_mouseMode = DirectX::Mouse::MODE_ABSOLUTE;
	m_mouse.get()->SetMode(DirectX::Mouse::MODE_ABSOLUTE);
}

void IO::setShowMouse(bool state)
{
	m_showMouse = state;
}

float IO::getMouseSensitivity()
{
	return m_mouseSensitivity;
}

void IO::setMouseSensitivity(float value)
{
	m_mouseSensitivity = value;
}

int IO::getKeyAsInteger(DirectX::Keyboard::Keys key)
{
	unsigned char ckey = (unsigned char)key;
	static const unsigned char d0 = (unsigned char)(DirectX::Keyboard::Keys::D0);
	static const unsigned char d9 = (unsigned char)(DirectX::Keyboard::Keys::D9);
	static const unsigned char num0 = (unsigned char)(DirectX::Keyboard::Keys::NumPad0);
	static const unsigned char num9 = (unsigned char)(DirectX::Keyboard::Keys::NumPad9);
	if (ckey >= d0 && ckey <= d9)
		return ckey - d0;
	else if (ckey >= num0 && ckey <= num9)
		return ckey - num0;
	return -1;
}

void IO::enableImguiInput()
{
	ImGui::GetIO().ConfigFlags &= ~ImGuiConfigFlags_NoMouse; // disable mouse input to imgui
}

void IO::disableImguiInput()
{
	ImGui::SetWindowFocus(nullptr); // remove focus from any window (tab may break mouse if this is not done)
	ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NoMouse; // enable mouse input to imgui
}

IO::IO()
{
	m_keyboardState = DirectX::Keyboard::State();
	m_mouseState = DirectX::Mouse::State();
	m_mouseMode = DirectX::Mouse::Mode();
	m_mouseMovement = DirectX::XMINT2();
	m_mouseMovementEventAccumulation = DirectX::XMINT2();
	m_mouseCoordinates = DirectX::XMINT2();
	
	// Initialize double-click tracking arrays
	for (int i = 0; i < MouseButtonCount; i++)
	{
		m_lastClickTime[i] = 0.0;
		m_lastClickPosition[i] = DirectX::XMINT2();
		m_doubleClickDetected[i] = false;
	}
}

bool IO::imguiBlockMouse()
{
	if (!Graphics::getInstance()->IsImGuiInitilized())
		return false;
	return ImGui::GetIO().WantCaptureMouse;
}

bool IO::imguiBlockKeyboard()
{
	if (!Graphics::getInstance()->IsImGuiInitilized())
		return false;
	return ImGui::GetIO().WantCaptureKeyboard;
}
