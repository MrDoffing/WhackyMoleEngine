#include "pch.h"
#include "MenuState.h"

MenuState::MenuState() : StateItem(State::MenuState)
{
	// Push state to m_stateStack
}

void MenuState::init()
{
}

void MenuState::update(double dt)
{
	// Update m_stateStack
	// Check if the state stack is empty
}

void MenuState::draw()
{
	// m_stateStack.draw();
}

void MenuState::drawUI()
{
	// m_stateStack.drawUI();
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
