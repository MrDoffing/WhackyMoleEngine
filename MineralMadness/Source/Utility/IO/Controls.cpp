#include "Controls.h"

Controls Controls::m_this;

Controls::Controls()
{
	m_bindings[ControlFunction::FORWARD].m_keyboardKey = Keyboard::Keys::W;
	m_bindings[ControlFunction::BACKWARD].m_keyboardKey = Keyboard::S;
	m_bindings[ControlFunction::LEFT].m_keyboardKey = Keyboard::Keys::A;
	m_bindings[ControlFunction::RIGHT].m_keyboardKey = Keyboard::Keys::D;
	m_bindings[ControlFunction::JUMP].m_keyboardKey = Keyboard::Keys::Space;
	m_bindings[ControlFunction::PAUSE].m_keyboardKey = Keyboard::Keys::Escape;

	m_bindings[ControlFunction::FORWARD].m_mouseButton = IO::MouseButton::LEFT;
	m_bindings[ControlFunction::BACKWARD].m_mouseButton = IO::MouseButton::RIGHT;
	m_bindings[ControlFunction::LEFT].m_mouseButton = IO::MouseButton(-1);
	m_bindings[ControlFunction::RIGHT].m_mouseButton = IO::MouseButton(-1);
	m_bindings[ControlFunction::JUMP].m_mouseButton = IO::MouseButton(-1);
	m_bindings[ControlFunction::PAUSE].m_mouseButton = IO::MouseButton(-1);
}

Controls::~Controls()
{
}

Controls* Controls::getInstance()
{
	return &m_this;
}

bool Controls::controlPressed(ControlFunction function)
{
	IO* in = IO::get();
	return in->keyPressed(m_this.m_bindings[function].m_keyboardKey) || in->mousePressed(m_this.m_bindings[function].m_mouseButton);
}

bool Controls::controlReleased(ControlFunction function)
{
	IO* in = IO::get();
	return in->keyReleased(m_this.m_bindings[function].m_keyboardKey) || in->mouseReleased(m_this.m_bindings[function].m_mouseButton);
}

bool Controls::controlDown(ControlFunction function)
{
	IO* in = IO::get();
	return in->keyDown(m_this.m_bindings[function].m_keyboardKey) || in->mouseDown(m_this.m_bindings[function].m_mouseButton);
}

bool Controls::controlUp(ControlFunction function)
{
	IO* in = IO::get();
	return in->keyUp(m_this.m_bindings[function].m_keyboardKey) || in->mouseUp(m_this.m_bindings[function].m_mouseButton);
}

