#include "pch.h"
#include "MenuState.h"
#include "States.h"
#include "IOHandler.h"

MenuState::MenuState() : StateItem("MenuState")
{
	// Push UI state to local state stack
	m_UIstateStack.push<StartUIState>();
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
	m_UIstateStack.update(dt);
	if (m_UIstateStack.isEmpty())
	{
		StateItem::pop_one(false);
	}
	//if (Client::getInstance()->getInMatch())
	//{
	//	push<PlayState>(); //Network state? Maybe playstate in the future?
	//}
}

void MenuState::draw()
{
	m_UIstateStack.draw();
}

void MenuState::drawUI()
{
	Graphics::getInstance()->get2DRenderTarget()->BeginDraw();
	m_UIstateStack.drawUI();

	if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE)
	{
		m_mouse.render();
	}
	Graphics::getInstance()->get2DRenderTarget()->EndDraw();
}

void MenuState::play()
{
	IO::get()->setMouseModeAbsolute();
	if (!m_UIstateStack.isEmpty())
	{
		m_UIstateStack.CurrentState()->play();
	}
}

void MenuState::pause()
{
}

void MenuState::restart()
{
}
