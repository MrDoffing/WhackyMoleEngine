#include "pch.h"
#include "MenuState.h"
#include "States.h"
#include "IOHandler.h"

MenuState::MenuState() : StateItem("MenuState")
{
	// Push UI state to local state stack
	m_stateStack.push<StartUIState>();
}

void MenuState::init()
{
	if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_RELATIVE)
		IO::get()->setMouseModeAbsolute();
}

void MenuState::update(double dt)
{
	if (IO::keyPressed(DirectX::Keyboard::Keys::Back))
		pop_one(false);
	// Update UI state stack
	m_stateStack.update(dt);
	if (m_stateStack.isEmpty()) {
		StateItem::pop_one(false);
	}
}

void MenuState::draw()
{
	m_stateStack.draw();
}

void MenuState::drawUI()
{
	m_stateStack.drawUI();
}

void MenuState::play()
{
}

void MenuState::pause()
{
}

void MenuState::restart()
{
}
