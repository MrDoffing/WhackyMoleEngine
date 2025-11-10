#include "pch.h"
#include "Controls.h"

Controls Controls::m_this;

Controls::Controls()
{
	m_defaultBindings[ControlFunction::UP].m_keyboardKey = DirectX::Keyboard::Keys::W;
	m_defaultBindings[ControlFunction::DOWN].m_keyboardKey = DirectX::Keyboard::S;
	m_defaultBindings[ControlFunction::LEFT].m_keyboardKey = DirectX::Keyboard::Keys::A;
	m_defaultBindings[ControlFunction::RIGHT].m_keyboardKey = DirectX::Keyboard::Keys::D;
	m_defaultBindings[ControlFunction::JUMP].m_keyboardKey = DirectX::Keyboard::Keys::Space;
	m_defaultBindings[ControlFunction::MOVEMENT].m_keyboardKey = DirectX::Keyboard::Keys::LeftShift;
	m_defaultBindings[ControlFunction::PRIMARY_SPECIAL].m_keyboardKey = DirectX::Keyboard::Keys(-1);
	m_defaultBindings[ControlFunction::PRIMARY].m_keyboardKey = DirectX::Keyboard::Keys(-1);
	m_defaultBindings[ControlFunction::SCANNER].m_keyboardKey = DirectX::Keyboard::Keys::E;
	m_defaultBindings[ControlFunction::TOOL_SWITCH].m_keyboardKey = DirectX::Keyboard::Keys(-1);
	m_defaultBindings[ControlFunction::ACTIVATE_POWER_UP].m_keyboardKey = DirectX::Keyboard::Keys::R;
	m_defaultBindings[ControlFunction::INTERACT].m_keyboardKey = DirectX::Keyboard::Keys::Q;
	m_defaultBindings[ControlFunction::PAUSE].m_keyboardKey = DirectX::Keyboard::Keys::Escape;
	m_defaultBindings[ControlFunction::SCOREBOARD].m_keyboardKey = DirectX::Keyboard::Keys::Tab;
	m_defaultBindings[ControlFunction::BACK].m_keyboardKey = DirectX::Keyboard::Keys::Escape;
	m_defaultBindings[ControlFunction::CONFIRM].m_keyboardKey = DirectX::Keyboard::Keys::Enter;
	m_defaultBindings[ControlFunction::CONTROLS_OVERVIEW].m_keyboardKey = DirectX::Keyboard::Keys::F1;

	m_defaultBindings[ControlFunction::UP].m_mouseButton = IO::MouseButton(-1);
	m_defaultBindings[ControlFunction::DOWN].m_mouseButton = IO::MouseButton(-1);
	m_defaultBindings[ControlFunction::LEFT].m_mouseButton = IO::MouseButton(-1);
	m_defaultBindings[ControlFunction::RIGHT].m_mouseButton = IO::MouseButton(-1);
	m_defaultBindings[ControlFunction::JUMP].m_mouseButton = IO::MouseButton(-1);
	m_defaultBindings[ControlFunction::MOVEMENT].m_mouseButton = IO::MouseButton::MIDDLE;
	m_defaultBindings[ControlFunction::PRIMARY_SPECIAL].m_mouseButton = IO::MouseButton::RIGHT;
	m_defaultBindings[ControlFunction::PRIMARY].m_mouseButton = IO::MouseButton::LEFT;
	m_defaultBindings[ControlFunction::SCANNER].m_mouseButton = IO::MouseButton(-1);
	m_defaultBindings[ControlFunction::TOOL_SWITCH].m_mouseButton = IO::MouseButton(-1);
	m_defaultBindings[ControlFunction::ACTIVATE_POWER_UP].m_mouseButton = IO::MouseButton(-1);
	m_defaultBindings[ControlFunction::INTERACT].m_mouseButton = IO::MouseButton(-1);
	m_defaultBindings[ControlFunction::PAUSE].m_mouseButton = IO::MouseButton(-1);
	m_defaultBindings[ControlFunction::SCOREBOARD].m_mouseButton = IO::MouseButton(-1);
	m_defaultBindings[ControlFunction::BACK].m_mouseButton = IO::MouseButton(-1);
	m_defaultBindings[ControlFunction::CONFIRM].m_mouseButton = IO::MouseButton::LEFT;
	m_defaultBindings[ControlFunction::CONTROLS_OVERVIEW].m_mouseButton = IO::MouseButton(-1);

	m_defaultBindings[ControlFunction::UP].m_gamePadButton = GamePadButton::D_UP;
	m_defaultBindings[ControlFunction::DOWN].m_gamePadButton = GamePadButton::D_DOWN;
	m_defaultBindings[ControlFunction::LEFT].m_gamePadButton = GamePadButton::D_LEFT;
	m_defaultBindings[ControlFunction::RIGHT].m_gamePadButton = GamePadButton::D_RIGHT;
	m_defaultBindings[ControlFunction::JUMP].m_gamePadButton = GamePadButton::A;
	m_defaultBindings[ControlFunction::MOVEMENT].m_gamePadButton = GamePadButton::LT;
	m_defaultBindings[ControlFunction::PRIMARY_SPECIAL].m_gamePadButton = GamePadButton::RB;
	m_defaultBindings[ControlFunction::PRIMARY].m_gamePadButton = GamePadButton::RT;
	m_defaultBindings[ControlFunction::SCANNER].m_gamePadButton = GamePadButton::B;
	m_defaultBindings[ControlFunction::TOOL_SWITCH].m_gamePadButton = GamePadButton::EMPTY;
	m_defaultBindings[ControlFunction::ACTIVATE_POWER_UP].m_gamePadButton = GamePadButton::X;
	m_defaultBindings[ControlFunction::INTERACT].m_gamePadButton = GamePadButton::Y;
	m_defaultBindings[ControlFunction::PAUSE].m_gamePadButton = GamePadButton::START;
	m_defaultBindings[ControlFunction::SCOREBOARD].m_gamePadButton = GamePadButton::D_UP;
	m_defaultBindings[ControlFunction::BACK].m_gamePadButton = GamePadButton::B;
	m_defaultBindings[ControlFunction::CONFIRM].m_gamePadButton = GamePadButton::A;
	m_defaultBindings[ControlFunction::CONTROLS_OVERVIEW].m_gamePadButton = GamePadButton::D_DOWN;

	for (int i = 0; i < ControlFunction::NR_OF_CONTROLS; i++)
	{
		m_bindings[i].m_keyboardKey = m_defaultBindings[i].m_keyboardKey;
		m_bindings[i].m_mouseButton = m_defaultBindings[i].m_mouseButton;
		m_bindings[i].m_gamePadButton = m_defaultBindings[i].m_gamePadButton;
	}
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
	if (!m_this.m_usingGamePad
		&& (IO::get()->keyUp(m_this.m_bindings[function].m_keyboardKey) || m_this.m_bindings[function].m_keyboardKey == DirectX::Keyboard::Keys(-1))
		&& (IO::get()->mouseUp(m_this.m_bindings[function].m_mouseButton) || m_this.m_bindings[function].m_mouseButton == IO::MouseButton(-1)))
	{
		return true;
	}
	else if (m_this.m_usingGamePad && GP::getInstance()->gamePadUp(m_this.m_bindings[function].m_gamePadButton))
	{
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

bool Controls::usingGamePad()
{
	return m_this.m_usingGamePad;
}

void Controls::setUsingGamePad(bool value)
{
	m_this.m_usingGamePad = value;
}

std::wstring Controls::getControllerType(ControlFunction function)
{
	std::wstring controllerType = L"NA";

	GP* gp = GP::getInstance();
	if (m_this.m_usingGamePad)
	{
		if (gp->getControllerType() == ControllerType::XBOX)
			controllerType = L"Xbox";
		else if ((gp->getControllerType() == ControllerType::DS4) || (gp->getControllerType() == ControllerType::DS5))
			controllerType = L"Playstation";
		else if ((gp->getControllerType() == ControllerType::JOY_CON) || (gp->getControllerType() == ControllerType::SWITCH_PRO))
			controllerType = L"Switch";
	}
	else
	{
		if (m_this.m_bindings[function].m_keyboardKey != DirectX::Keyboard::Keys(-1))
			controllerType = L"Keyboard";
		else if (m_this.m_bindings[function].m_mouseButton != IO::MouseButton(-1))
			controllerType = L"Mouse";
	}

	return controllerType;
}

std::wstring Controls::getBinding(ControlFunction function)
{
	std::wstring keyBinding = L"NA";

	GP* gp = GP::getInstance();

	if (m_this.m_usingGamePad)
	{
		// Find the right string depending on function and current controller type
		if (m_this.m_bindings[function].m_gamePadButton == GamePadButton::EMPTY)
			keyBinding = L"NA";
		else if (gp->getControllerType() == ControllerType::XBOX)
			keyBinding = m_this.m_xboxButtons[m_this.m_bindings[function].m_gamePadButton];
		else if ((gp->getControllerType() == ControllerType::DS4) || (gp->getControllerType() == ControllerType::DS5))
			keyBinding = m_this.m_playstationButtons[m_this.m_bindings[function].m_gamePadButton];
		else if ((gp->getControllerType() == ControllerType::JOY_CON) || (gp->getControllerType() == ControllerType::SWITCH_PRO))
			keyBinding = m_this.m_nintendoButtons[m_this.m_bindings[function].m_gamePadButton];
	}
	else
	{
		// Find the right string depending on function and whether keyboard, mouse or both are used
		if (m_this.m_bindings[function].m_keyboardKey == DirectX::Keyboard::Keys(-1) && m_this.m_bindings[function].m_mouseButton == IO::MouseButton(-1))
			keyBinding = L"NA";
		else if (m_this.m_bindings[function].m_keyboardKey != DirectX::Keyboard::Keys(-1))
			keyBinding = m_this.m_keyboardKeys[m_this.m_bindings[function].m_keyboardKey];
		else if (m_this.m_bindings[function].m_mouseButton != IO::MouseButton(-1))
			keyBinding = m_this.m_mouseButtons[m_this.m_bindings[function].m_mouseButton];
		//else
			//keyBinding = m_this.m_keyboardKeys[m_this.m_bindings[function].m_keyboardKey] + L" or " + m_this.m_mouseButtons[m_this.m_bindings[function].m_mouseButton];
	}

	return keyBinding;
}

std::wstring Controls::getKeyboardString(ControlFunction function)
{
	if (m_this.m_bindings[function].m_keyboardKey == DirectX::Keyboard::Keys(-1))
		return L"NA";
	else
		return m_this.m_keyboardKeys[m_this.m_bindings[function].m_keyboardKey];
}

std::wstring Controls::getMouseString(ControlFunction function)
{
	if (m_this.m_bindings[function].m_mouseButton == -1)
		return L"NA";
	else
		return m_this.m_mouseButtons[m_this.m_bindings[function].m_mouseButton];
}

std::wstring Controls::getXboxString(ControlFunction function)
{
	if (m_this.m_bindings[function].m_gamePadButton == GamePadButton::EMPTY)
		return L"NA";
	else
		return  m_this.m_xboxButtons[static_cast<int>(m_this.m_bindings[function].m_gamePadButton)];
}

std::wstring Controls::getPlaystationString(ControlFunction function)
{
	if (m_this.m_bindings[function].m_gamePadButton == GamePadButton::EMPTY)
		return L"NA";
	else
		return m_this.m_playstationButtons[static_cast<int>(m_this.m_bindings[function].m_gamePadButton)];
}

std::wstring Controls::getSwitchString(ControlFunction function)
{
	if (m_this.m_bindings[function].m_gamePadButton == GamePadButton::EMPTY)
		return L"NA";
	else
		return m_this.m_nintendoButtons[static_cast<int>(m_this.m_bindings[function].m_gamePadButton)];
}

std::wstring Controls::getGamePadString(ControlFunction function)
{
	GP* gp = GP::getInstance();

	if (m_this.m_bindings[function].m_gamePadButton == GamePadButton::EMPTY)
		return L"NA";
	else if (gp->getControllerType() == ControllerType::XBOX)
		return m_this.m_xboxButtons[m_this.m_bindings[function].m_gamePadButton];
	else if ((gp->getControllerType() == ControllerType::DS4) || (gp->getControllerType() == ControllerType::DS5))
		return m_this.m_playstationButtons[m_this.m_bindings[function].m_gamePadButton];
	else if ((gp->getControllerType() == ControllerType::JOY_CON) || (gp->getControllerType() == ControllerType::SWITCH_PRO))
		return m_this.m_nintendoButtons[m_this.m_bindings[function].m_gamePadButton];

	return L"NA";
}

void Controls::resetDefaults()
{
	for (int i = 0; i < ControlFunction::NR_OF_CONTROLS; i++)
	{
		m_this.m_bindings[i].m_keyboardKey = m_this.m_defaultBindings[i].m_keyboardKey;
		m_this.m_bindings[i].m_mouseButton = m_this.m_defaultBindings[i].m_mouseButton;
		m_this.m_bindings[i].m_gamePadButton = m_this.m_defaultBindings[i].m_gamePadButton;
	}
}

float3 Controls::getHorizontalMovementInput()
{
	GP* gp = GP::getInstance();
	float3 horizontalMovement;
	horizontalMovement = float3(
		float(IO::get()->keyDown(m_this.m_bindings[Controls::RIGHT].m_keyboardKey) - IO::get()->keyDown(m_this.m_bindings[Controls::LEFT].m_keyboardKey)),
		0,
		float(IO::get()->keyDown(m_this.m_bindings[Controls::UP].m_keyboardKey) - IO::get()->keyDown(m_this.m_bindings[Controls::DOWN].m_keyboardKey)));
	if (horizontalMovement.Length() > 0.f) {
		// Note: Dont need to set 'm_usingGamePad' as it will be handled in Controls::controlDown func.
		horizontalMovement.Normalize();
	}
	else if (gp->leftStickX() != 0.0f || gp->leftStickY() != 0.0f) {
		m_this.m_usingGamePad = true;
		horizontalMovement = float3(gp->leftStickX(), 0, gp->leftStickY());
	}
	return horizontalMovement;
}

