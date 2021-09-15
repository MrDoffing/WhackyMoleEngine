#include "pch.h"
#include "IOHandler.h"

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
		DirectX::Keyboard::ProcessMessage(message, wParam, lParam);
		DirectX::Mouse::ProcessMessage(message, wParam, lParam);
		break;

	case WM_MOUSEMOVE:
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
		DirectX::Mouse::ProcessMessage(message, wParam, lParam);
		break;

	case WM_KEYDOWN:
	case WM_SYSKEYDOWN:
	case WM_KEYUP:
	case WM_SYSKEYUP:
		DirectX::Keyboard::ProcessMessage(message, wParam, lParam);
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
	m_mouseMovement = XMINT2(m_mouseMovement.x + mouse_event.lLastX, m_mouseMovement.y + mouse_event.lLastY);
}

void IO::event_frameReset()
{
	m_mouseMovement = XMINT2();
}

void IO::initilize(HWND hwnd)
{
	//key board
	m_keyboard = make_unique<Keyboard>(Keyboard());

	// mouse
	m_mouse = make_unique<Mouse>(Mouse());
	m_mouse->SetWindow(hwnd);
}

void IO::update()
{
	m_keyboardState = m_keyboard->GetState();
	m_mouseState = m_mouse->GetState();

	m_keyboardTracker.Update(m_keyboardState);
	m_mouseTracker.Update(m_mouseState);
}

bool IO::keyPressed(Keyboard::Keys key)
{
	return IO::get()->m_keyboardTracker.IsKeyPressed(key);
}

bool IO::keyReleased(Keyboard::Keys key)
{
	return IO::get()->m_keyboardTracker.IsKeyReleased(key);
}

bool IO::keyDown(Keyboard::Keys key)
{
	return IO::get()->m_keyboardState.IsKeyDown(key);
}

bool IO::keyUp(Keyboard::Keys key)
{
	return IO::get()->m_keyboardState.IsKeyUp(key);
}

bool IO::mousePressed(MouseButton btn)
{
	IO* io = IO::get();
	Mouse::ButtonStateTracker::ButtonState state;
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
	return state == Mouse::ButtonStateTracker::PRESSED;
}

bool IO::mouseReleased(MouseButton btn)
{
	IO* io = IO::get();
	Mouse::ButtonStateTracker::ButtonState state;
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
	return state == Mouse::ButtonStateTracker::RELEASED;
}

bool IO::mouseDown(MouseButton btn)
{
	IO* io = IO::get();
	Mouse::ButtonStateTracker::ButtonState state;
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
	return state == Mouse::ButtonStateTracker::HELD;
}

bool IO::mouseUp(MouseButton btn)
{
	IO* io = IO::get();
	Mouse::ButtonStateTracker::ButtonState state;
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
	return state == Mouse::ButtonStateTracker::UP;
}

int IO::scrollWheel()
{
	return IO::get()->m_mouseState.scrollWheelValue;
}

XMINT2 IO::mouseMovement()
{
	return IO::get()->m_mouseMovement;
}

Keyboard::Keys IO::checkKeyPress()
{
	// Go through each of the keys and see if any are pressed
	for (unsigned char i = 10; i < 0xff; i++)
	{
		// Return whenever a pressed key is found. 0x9 (tab) caused issues for some reason and is therefore excluded.
		if (m_this.keyPressed(Keyboard::Keys(i)) && i != 0x9) 
		{
			return Keyboard::Keys(i);
		}
	}
	return Keyboard::Keys(-1);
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

const Mouse::Mode IO::getMouseMode()
{
	return m_mouseMode;
}

void IO::setMouseModeRelative()
{
	m_mouseMode = Mouse::MODE_RELATIVE;
	m_mouse.get()->SetMode(Mouse::MODE_RELATIVE);
	m_mouse.get()->SetVisible(false);
}

void IO::setMouseModeAbsolute()
{
	m_mouseMode = Mouse::MODE_ABSOLUTE;
	m_mouse.get()->SetVisible(true);
	m_mouse.get()->SetMode(Mouse::MODE_ABSOLUTE);
}

IO::IO()
{

}
