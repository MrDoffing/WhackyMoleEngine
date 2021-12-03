#include "pch.h"
#include "MenuState.h"
#include "States.h"
#include "IOHandler.h"
#include "GamePadHandler.h"

void MenuState::onEvent(const Event* e)
{
	EventID id = e->getID();
	if (StartGameEvent::getEventID() == id)
	{
		push<PlayState>();
	}
}

MenuState::MenuState() : StateItem("MenuState")
{
	EventListener::attach<StartGameEvent>();

	// Push UI state to local state stack
	m_UIstateStack.push<StartUIState>();

	//AudioController* ac = AudioController::getInstance();
	//m_menuMusic = ac->createSound("in_game", true, SoundType::Music);
	m_menuMusic.createSound("in_game", SoundType::Music, true);
}

MenuState::~MenuState()
{
	//AudioController* ac = AudioController::getInstance();
	//ac->deleteSound(m_menuMusic);
}

void MenuState::init()
{
	if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_RELATIVE)
		IO::get()->setMouseModeAbsolute();
}

void MenuState::update(double dt)
{
	/*if (IO::keyPressed(DirectX::Keyboard::Keys::Back))
		pop_one(false);*/
	// Update UI state stack
	m_UIstateStack.update(dt);
	if (m_UIstateStack.isEmpty())
	{
		StateItem::pop_one(false);
	}
	if (Client::getInstance()->m_inMatch || Client::getInstance()->m_spectator)
	{
		push<PlayState>();
	}
}

void MenuState::draw()
{
	m_UIstateStack.draw();
}

void MenuState::drawUI()
{
	m_UIstateStack.drawUI();
}

void MenuState::play()
{
	IO::get()->setMouseModeAbsolute();
	if (!m_UIstateStack.isEmpty())
	{
		m_UIstateStack.CurrentState()->play();
	}

	GP::getInstance()->stopAllVibrations();

	//AudioController* ac = AudioController::getInstance();
	//ac->timeOffset(m_menuMusic, 0.0f);
	//ac->play(m_menuMusic, true);
	m_menuMusic.setTimeOffset(0.0f);
	m_menuMusic.play();
}

void MenuState::pause()
{
	//AudioController* ac = AudioController::getInstance();
	//ac->pause(m_menuMusic);
	m_menuMusic.play();
}

void MenuState::restart()
{
}
