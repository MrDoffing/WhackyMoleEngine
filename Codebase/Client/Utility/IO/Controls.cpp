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

	m_bindings[ControlFunction::FORWARD].m_gamePadButton = GP::GamePadButton::D_UP;
	m_bindings[ControlFunction::BACKWARD].m_gamePadButton = GP::GamePadButton::D_DOWN;
	m_bindings[ControlFunction::LEFT].m_gamePadButton = GP::GamePadButton::D_LEFT;
	m_bindings[ControlFunction::RIGHT].m_gamePadButton = GP::GamePadButton::D_RIGHT;
	m_bindings[ControlFunction::JUMP].m_gamePadButton = GP::GamePadButton::A;
	m_bindings[ControlFunction::GRAPPLE].m_gamePadButton = GP::GamePadButton::LB;
	m_bindings[ControlFunction::THROW].m_gamePadButton = GP::GamePadButton::LT;
	m_bindings[ControlFunction::DIG].m_gamePadButton = GP::GamePadButton::RT;
	m_bindings[ControlFunction::SCAN].m_gamePadButton = GP::GamePadButton::RB;
	m_bindings[ControlFunction::INTERACT].m_gamePadButton = GP::GamePadButton::X;
	m_bindings[ControlFunction::PAUSE].m_gamePadButton = GP::GamePadButton::START;
	m_bindings[ControlFunction::SCOREBOARD].m_gamePadButton = GP::GamePadButton::Y;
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

bool Controls::controlPressed(ControlFunction function)
{
	IO* in = IO::get();
	GP* gp = GP::getInstance();

	return in->keyPressed(m_this.m_bindings[function].m_keyboardKey) || 
		in->mousePressed(m_this.m_bindings[function].m_mouseButton) ||
		gp->gamePadPressed(m_this.m_bindings[function].m_gamePadButton);
}

bool Controls::controlReleased(ControlFunction function)
{
	IO* in = IO::get();
	GP* gp = GP::getInstance();

	return in->keyReleased(m_this.m_bindings[function].m_keyboardKey) || 
		in->mouseReleased(m_this.m_bindings[function].m_mouseButton) ||
		gp->gamePadReleased(m_this.m_bindings[function].m_gamePadButton);
}

bool Controls::controlDown(ControlFunction function)
{
	IO* in = IO::get();
	GP* gp = GP::getInstance();

	return in->keyDown(m_this.m_bindings[function].m_keyboardKey) ||
		in->mouseDown(m_this.m_bindings[function].m_mouseButton) ||
		gp->gamePadDown(m_this.m_bindings[function].m_gamePadButton);
}

bool Controls::controlUp(ControlFunction function)
{
	IO* in = IO::get();
	GP* gp = GP::getInstance();

	return in->keyUp(m_this.m_bindings[function].m_keyboardKey) ||
		in->mouseUp(m_this.m_bindings[function].m_mouseButton) ||
		gp->gamePadUp(m_this.m_bindings[function].m_gamePadButton);
}

void Controls::reMapControl(ControlFunction function, DirectX::Keyboard::Keys keyboardKey)
{
	m_this.m_bindings[function].m_keyboardKey = keyboardKey;
}

void Controls::reMapControl(ControlFunction function, IO::MouseButton mouseButton)
{
	m_this.m_bindings[function].m_mouseButton = mouseButton;
}

