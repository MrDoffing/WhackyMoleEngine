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

    case WM_INPUT: {
        UINT dwSize = sizeof(RAWINPUT);
        static BYTE lpb[sizeof(RAWINPUT)];

        GetRawInputData((HRAWINPUT)lParam, RID_INPUT, lpb, &dwSize, sizeof(RAWINPUTHEADER));

        RAWINPUT* raw = (RAWINPUT*)lpb;

        if (raw->header.dwType == RIM_TYPEMOUSE) {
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
    m_mouseMovement =
        XMINT2(m_mouseMovement.x + mouse_event.lLastX, m_mouseMovement.y + mouse_event.lLastY);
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
	m_keyboard_state = m_keyboard->GetState();
	m_mouse_state = m_mouse->GetState();

	m_keyboard_tracker.Update(m_keyboard_state);
	m_mouse_tracker.Update(m_mouse_state);
}

bool IO::keyPressed(Keyboard::Keys key)
{
    if (imguiBlockKeyboard())
        return false;
    return IO::get()->m_keyboard_tracker.IsKeyPressed(key);
}

bool IO::keyReleased(Keyboard::Keys key)
{
    if (imguiBlockKeyboard())
        return false;
    return IO::get()->m_keyboard_tracker.IsKeyReleased(key);
}

bool IO::keyDown(Keyboard::Keys key)
{
    if (imguiBlockKeyboard())
        return false;
    return IO::get()->m_keyboard_state.IsKeyDown(key);
}

bool IO::keyUp(Keyboard::Keys key)
{
    if (imguiBlockKeyboard())
        return false;
    return IO::get()->m_keyboard_state.IsKeyUp(key);
}

bool IO::mousePressed(MouseButton btn)
{
    if (imguiBlockMouse())
        return false;
    IO* io = IO::get();
    Mouse::ButtonStateTracker::ButtonState state;
    switch (btn) {
    case LEFT:
        state = io->m_mouse_tracker.leftButton;
        break;
    case RIGHT:
        state = io->m_mouse_tracker.rightButton;
        break;
    case MIDDLE:
        state = io->m_mouse_tracker.middleButton;
        break;
    default:
        return false;
    }
    return state == Mouse::ButtonStateTracker::PRESSED;
}

bool IO::mouseReleased(MouseButton btn)
{
    if (imguiBlockMouse())
        return false;
    IO* io = IO::get();
    Mouse::ButtonStateTracker::ButtonState state;
    switch (btn) {
    case LEFT:
        state = io->m_mouse_tracker.leftButton;
        break;
    case RIGHT:
        state = io->m_mouse_tracker.rightButton;
        break;
    case MIDDLE:
        state = io->m_mouse_tracker.middleButton;
        break;
    default:
        return false;
    }
    return state == Mouse::ButtonStateTracker::RELEASED;
}

bool IO::mouseDown(MouseButton btn)
{
    if (imguiBlockMouse())
        return false;
    IO* io = IO::get();
    Mouse::ButtonStateTracker::ButtonState state;
    switch (btn) {
    case LEFT:
        state = io->m_mouse_tracker.leftButton;
        break;
    case RIGHT:
        state = io->m_mouse_tracker.rightButton;
        break;
    case MIDDLE:
        state = io->m_mouse_tracker.middleButton;
        break;
    default:
        return false;
    }
    return state == Mouse::ButtonStateTracker::HELD;
}

bool IO::mouseUp(MouseButton btn)
{
    if (imguiBlockMouse())
        return false;
    IO* io = IO::get();
    Mouse::ButtonStateTracker::ButtonState state;
    switch (btn) {
    case LEFT:
        state = io->m_mouse_tracker.leftButton;
        break;
    case RIGHT:
        state = io->m_mouse_tracker.rightButton;
        break;
    case MIDDLE:
        state = io->m_mouse_tracker.middleButton;
        break;
    default:
        return false;
    }
    return state == Mouse::ButtonStateTracker::UP;
}

int IO::scrollWheel()
{
    return IO::get()->m_mouse_state.scrollWheelValue;
}

XMINT2 IO::mouseMovement()
{
    return IO::get()->m_mouseMovement;
}

const Mouse::Mode IO::getMouseMode()
{
    return m_mouse_mode;
}

void IO::setMouseModeRelative()
{
    m_mouse_mode = Mouse::MODE_RELATIVE;
    m_mouse.get()->SetMode(Mouse::MODE_RELATIVE);
    m_mouse.get()->SetVisible(false);
}

void IO::setMouseModeAbsolute()
{
    m_mouse_mode = Mouse::MODE_ABSOLUTE;
    m_mouse.get()->SetVisible(true);
    m_mouse.get()->SetMode(Mouse::MODE_ABSOLUTE);
}

bool IO::imguiBlockMouse()
{
    return false;
    return ImGui::GetIO().WantCaptureMouse;
}

bool IO::imguiBlockKeyboard()
{
    return false;
    return ImGui::GetIO().WantCaptureKeyboard;
}

IO::IO() {

}
