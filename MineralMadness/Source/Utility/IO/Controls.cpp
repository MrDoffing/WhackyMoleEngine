#include "Controls.h"

Controls Controls::m_this;

Controls::Controls()
{
	m_bindings[ControlFunction::FORWARD].keyboardKey = Keyboard::Keys::W;
	//m_bindings[ControlFunction::FORWARD].mouseButton = IO::RIGHT;

	m_bindings[ControlFunction::BACKWARD].keyboardKey = Keyboard::S;

	m_bindings[ControlFunction::LEFT].keyboardKey = Keyboard::Keys::A;

	m_bindings[ControlFunction::RIGHT].keyboardKey = Keyboard::Keys::D;

	m_bindings[ControlFunction::JUMP].keyboardKey = Keyboard::Keys::Space;

	m_bindings[ControlFunction::PAUSE].keyboardKey = Keyboard::Keys::Escape;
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
	return in->keyPressed(m_this.m_bindings[function].keyboardKey);
}

bool Controls::controlReleased(ControlFunction function)
{
	IO* in = IO::get();
	return in->keyReleased(m_this.m_bindings[function].keyboardKey);
}

bool Controls::controlDown(ControlFunction function)
{
	IO* in = IO::get();
	return in->keyDown(m_this.m_bindings[function].keyboardKey);
}

bool Controls::controlUp(ControlFunction function)
{
	IO* in = IO::get();
	return in->keyUp(m_this.m_bindings[function].keyboardKey);
}

