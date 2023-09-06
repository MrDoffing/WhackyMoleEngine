#include "pch.h"
#include "MenuState.h"
#include "States.h"
#include "IOHandler.h"
#include "GamePadHandler.h"
#include "MeshRepository.h"
#include "AnimationRepository.h"

void MenuState::onEvent(const Event* e)
{
	EventID id = e->getID();
	if (StartGameEvent::getEventID() == id)
		push<PlayState>();
	else if (StartEditorEvent::getEventID() == id)
		push<EditorState>();
	else if (BenchmarkEvent::getEventID() == id)
		push<BenchmarkState>();
}

MenuState::MenuState() : StateItem("MenuState")
{
	EventListener::attach<StartGameEvent>();
	EventListener::attach<StartEditorEvent>();
	EventListener::attach<BenchmarkEvent>();

	// Push UI state to local state stack
	m_UIstateStack.push<StartUIState>();

	m_menuMusic.createSound("in_game", SoundType::Music, true);

	MeshRepository::getInstance()->preloadMeshes();
	AnimationRepository::getInstance()->preloadMeshes();
}

MenuState::~MenuState()
{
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

	if (Client::getInstance()->m_gameState == ClientGameState::loadingGame)
	{
		push<PlayState>();
	}
	else if (Client::getInstance()->m_gameState == ClientGameState::spectateGame)
	{
		LobbyUIState* state = dynamic_cast<LobbyUIState*>(m_UIstateStack.CurrentState());
		if (state == nullptr) // if not already LobbyUIState, then push it instead
			m_UIstateStack.push<LobbyUIState>();
		push<SpectateState>();
	}

	// DEBUG
	//if (IO::get()->keyDown(DirectX::Keyboard::LeftControl) && IO::get()->keyPressed(DirectX::Keyboard::M)) {
	//	push<PostMatchScoreState>();
	//}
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

	m_menuMusic.setTimeOffset(0.0f);
	m_menuMusic.play(true);
}

void MenuState::pause()
{
	m_menuMusic.pause();
}

void MenuState::restart()
{
}
