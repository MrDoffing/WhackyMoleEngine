#include "pch.h"
#include "Controls.h"

Controls Controls::m_this;

Controls::Controls()
{
	m_bindings[ControlFunction::FORWARD].m_keyboardKey = DirectX::Keyboard::Keys::W;
	m_bindings[ControlFunction::BACKWARD].m_keyboardKey = DirectX::Keyboard::S;
	m_bindings[ControlFunction::LEFT].m_keyboardKey = DirectX::Keyboard::Keys::A;
	m_bindings[ControlFunction::RIGHT].m_keyboardKey = DirectX::Keyboard::Keys::D;
	m_bindings[ControlFunction::JUMP].m_keyboardKey = DirectX::Keyboard::Keys::Space;
	m_bindings[ControlFunction::GRAPPLE].m_keyboardKey = DirectX::Keyboard::Keys::E;
	m_bindings[ControlFunction::THROW].m_keyboardKey = DirectX::Keyboard::Keys(-1);
	m_bindings[ControlFunction::DIG].m_keyboardKey = DirectX::Keyboard::Keys(-1);
	m_bindings[ControlFunction::SCAN].m_keyboardKey = DirectX::Keyboard::Keys::Q;
	m_bindings[ControlFunction::INTERACT].m_keyboardKey = DirectX::Keyboard::Keys::F;
	m_bindings[ControlFunction::PAUSE].m_keyboardKey = DirectX::Keyboard::Keys::Escape;
	m_bindings[ControlFunction::SCOREBOARD].m_keyboardKey = DirectX::Keyboard::Keys::Tab;

	m_bindings[ControlFunction::FORWARD].m_mouseButton = IO::MouseButton(-1);
	m_bindings[ControlFunction::BACKWARD].m_mouseButton = IO::MouseButton(-1);
	m_bindings[ControlFunction::LEFT].m_mouseButton = IO::MouseButton(-1);
	m_bindings[ControlFunction::RIGHT].m_mouseButton = IO::MouseButton(-1);
	m_bindings[ControlFunction::JUMP].m_mouseButton = IO::MouseButton(-1);
	m_bindings[ControlFunction::GRAPPLE].m_mouseButton = IO::MouseButton::MIDDLE;
	m_bindings[ControlFunction::THROW].m_mouseButton = IO::MouseButton::RIGHT;
	m_bindings[ControlFunction::DIG].m_mouseButton = IO::MouseButton::LEFT;
	m_bindings[ControlFunction::SCAN].m_mouseButton = IO::MouseButton(-1);
	m_bindings[ControlFunction::INTERACT].m_mouseButton = IO::MouseButton(-1);
	m_bindings[ControlFunction::PAUSE].m_mouseButton = IO::MouseButton(-1);
	m_bindings[ControlFunction::SCOREBOARD].m_mouseButton = IO::MouseButton(-1);

	m_preset1[ControlFunction::FORWARD] = GamePadButton::D_UP;
	m_preset1[ControlFunction::BACKWARD] = GamePadButton::D_DOWN;
	m_preset1[ControlFunction::LEFT] = GamePadButton::D_LEFT;
	m_preset1[ControlFunction::RIGHT] = GamePadButton::D_RIGHT;
	m_preset1[ControlFunction::JUMP] = GamePadButton::A;
	m_preset1[ControlFunction::GRAPPLE] = GamePadButton::LB;
	m_preset1[ControlFunction::THROW] = GamePadButton::LT;
	m_preset1[ControlFunction::DIG] = GamePadButton::RT;
	m_preset1[ControlFunction::SCAN] = GamePadButton::RS;
	m_preset1[ControlFunction::INTERACT] = GamePadButton::X;
	m_preset1[ControlFunction::PAUSE] = GamePadButton::START;
	m_preset1[ControlFunction::SCOREBOARD] = GamePadButton::Y;

	m_preset2[ControlFunction::FORWARD] = GamePadButton::D_UP;
	m_preset2[ControlFunction::BACKWARD] = GamePadButton::D_DOWN;
	m_preset2[ControlFunction::LEFT] = GamePadButton::D_LEFT;
	m_preset2[ControlFunction::RIGHT] = GamePadButton::D_RIGHT;
	m_preset2[ControlFunction::JUMP] = GamePadButton::A;
	m_preset2[ControlFunction::GRAPPLE] = GamePadButton::LT;
	m_preset2[ControlFunction::THROW] = GamePadButton::RB;
	m_preset2[ControlFunction::DIG] = GamePadButton::RT;
	m_preset2[ControlFunction::SCAN] = GamePadButton::RS;
	m_preset2[ControlFunction::INTERACT] = GamePadButton::X;
	m_preset2[ControlFunction::PAUSE] = GamePadButton::START;
	m_preset2[ControlFunction::SCOREBOARD] = GamePadButton::Y;

	m_preset3[ControlFunction::FORWARD] = GamePadButton::D_UP;
	m_preset3[ControlFunction::BACKWARD] = GamePadButton::D_DOWN;
	m_preset3[ControlFunction::LEFT] = GamePadButton::D_LEFT;
	m_preset3[ControlFunction::RIGHT] = GamePadButton::D_RIGHT;
	m_preset3[ControlFunction::JUMP] = GamePadButton::A;
	m_preset3[ControlFunction::GRAPPLE] = GamePadButton::LT;
	m_preset3[ControlFunction::THROW] = GamePadButton::RB;
	m_preset3[ControlFunction::DIG] = GamePadButton::RT;
	m_preset3[ControlFunction::SCAN] = GamePadButton::LB;
	m_preset3[ControlFunction::INTERACT] = GamePadButton::X;
	m_preset3[ControlFunction::PAUSE] = GamePadButton::START;
	m_preset3[ControlFunction::SCOREBOARD] = GamePadButton::VIEW;

	setPreset(1);
}

Controls::~Controls()
{
}

Controls* Controls::getInstance()
{
	return &m_this;
}

DirectX::Keyboard::Keys Controls::getKeyboardBinding(ControlFunction function)
{
	return m_this.m_bindings[function].m_keyboardKey;
}

IO::MouseButton Controls::getMouseBinding(ControlFunction function)
{
	return m_this.m_bindings[function].m_mouseButton;
}

GamePadButton Controls::getGamePadBinding(ControlFunction function)
{
	return m_this.m_bindings[function].m_gamePadButton;
}

bool Controls::controlPressed(ControlFunction function)
{
	if (IO::get()->keyPressed(m_this.m_bindings[function].m_keyboardKey) || IO::get()->mousePressed(m_this.m_bindings[function].m_mouseButton))
	{
		m_this.m_usingGamePad = false;
		return true;
	}
	else if (GP::getInstance()->gamePadPressed(m_this.m_bindings[function].m_gamePadButton))
	{
		m_this.m_usingGamePad = true;
		return true;
	}
	return false;
}

bool Controls::controlReleased(ControlFunction function)
{
	if (IO::get()->keyReleased(m_this.m_bindings[function].m_keyboardKey) || IO::get()->mouseReleased(m_this.m_bindings[function].m_mouseButton))
	{
		m_this.m_usingGamePad = false;
		return true;
	}
	else if (GP::getInstance()->gamePadReleased(m_this.m_bindings[function].m_gamePadButton))
	{
		m_this.m_usingGamePad = true;
		return true;
	}
	return false;
}

bool Controls::controlDown(ControlFunction function)
{
	if (IO::get()->keyDown(m_this.m_bindings[function].m_keyboardKey) || IO::get()->mouseDown(m_this.m_bindings[function].m_mouseButton))
	{
		m_this.m_usingGamePad = false;
		return true;
	}
	else if (GP::getInstance()->gamePadDown(m_this.m_bindings[function].m_gamePadButton))
	{
		m_this.m_usingGamePad = true;
		return true;
	}
	return false;
}

bool Controls::controlUp(ControlFunction function)
{
	if (IO::get()->keyUp(m_this.m_bindings[function].m_keyboardKey) || IO::get()->mouseUp(m_this.m_bindings[function].m_mouseButton))
	{
		m_this.m_usingGamePad = false;
		return true;
	}
	else if (GP::getInstance()->gamePadUp(m_this.m_bindings[function].m_gamePadButton))
	{
		m_this.m_usingGamePad = true;
		return true;
	}
	return false;
}

void Controls::reMapControl(ControlFunction function, DirectX::Keyboard::Keys keyboardKey)
{
	m_this.m_bindings[function].m_keyboardKey = keyboardKey;
}

void Controls::reMapControl(ControlFunction function, IO::MouseButton mouseButton)
{
	m_this.m_bindings[function].m_mouseButton = mouseButton;
}

void Controls::reMapControl(ControlFunction function, GamePadButton gamePadButton)
{
	m_this.m_bindings[function].m_gamePadButton = gamePadButton;
}

void Controls::setPreset(int preset)
{
	if (preset == 1)
		for (int i = 0; i < NR_OF_CONTROL_BINDINGS; i++)
			m_this.m_bindings[i].m_gamePadButton = m_this.m_preset1[i];
	else if (preset == 2)
		for (int i = 0; i < NR_OF_CONTROL_BINDINGS; i++)
			m_this.m_bindings[i].m_gamePadButton = m_this.m_preset2[i];
	else if (preset == 3)
		for (int i = 0; i < NR_OF_CONTROL_BINDINGS; i++)
			m_this.m_bindings[i].m_gamePadButton = m_this.m_preset3[i];
}

bool Controls::usingGamePad()
{
	return m_this.m_usingGamePad;
}

void Controls::setUsingGamePad(bool value)
{
	m_this.m_usingGamePad = value;
}

std::wstring Controls::getBinding(ControlFunction function)
{
	GP* gp = GP::getInstance();

	if (m_this.m_usingGamePad)
	{
		// Find the right string depending on function and current controller type
		if (m_this.m_bindings[function].m_gamePadButton == -1)
			return L"[N/A]";
		else if (gp->getControllerType() == ControllerType::XBOX)
			return L"[" + m_this.m_xboxButtons[m_this.m_bindings[function].m_gamePadButton] + L"]";
		else if ((gp->getControllerType() == ControllerType::DS4) || (gp->getControllerType() == ControllerType::DS5))
			return L"[" + m_this.m_playstationButtons[m_this.m_bindings[function].m_gamePadButton] + L"]";
		else if ((gp->getControllerType() == ControllerType::JOY_CON) || (gp->getControllerType() == ControllerType::SWITCH_PRO))
			return L"[" + m_this.m_nintendoButtons[m_this.m_bindings[function].m_gamePadButton] + L"]";
	}
	else
	{
		// Find the right string depending on function and whether keyboard, mouse or both are used
		if (m_this.m_bindings[function].m_keyboardKey == DirectX::Keyboard::Keys(-1) && m_this.m_bindings[function].m_mouseButton == -1)
			return L"[N/A]";
		else if (m_this.m_bindings[function].m_keyboardKey == DirectX::Keyboard::Keys(-1) && m_this.m_bindings[function].m_mouseButton != -1)
			return L"[" + m_this.m_mouseButtons[m_this.m_bindings[function].m_mouseButton] + L"]";
		else if (m_this.m_bindings[function].m_keyboardKey != DirectX::Keyboard::Keys(-1) && m_this.m_bindings[function].m_mouseButton == -1)
			return L"[" + m_this.m_keyboardKeys[m_this.m_bindings[function].m_keyboardKey] + L"]";
		else
			return L"[" + m_this.m_keyboardKeys[m_this.m_bindings[function].m_keyboardKey] + L"] or [" + m_this.m_mouseButtons[m_this.m_bindings[function].m_mouseButton] + L"]";
	}

	return L"[N/A]";
}

