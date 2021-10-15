#include "pch.h"
#include "LobbyUIState.h"
#include "Client.h"

LobbyUIState::LobbyUIState() : StateItem("LobbyUIState")
{
}

void LobbyUIState::init()
{
	// Create the most common formats we will use
	m_buttonTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);

	// Create button
	m_backButton = std::make_shared<Button>(GridPosition(GRID_X::X1, 150.0f, 50.0f, GRID_Y::Y20), m_buttonTextFormat, L"BACK", 10.0f);
	m_lobbyName = std::make_shared<Text>(GridPosition(GRID_X::X10, 100.0f, GRID_Y::Y1, 50.0f), m_buttonTextFormat, L"Lobby name"); //I want this at center of the screen
	/*for (size_t i = 0; i < m_playerNames.size(); i++)
	{
		m_playerNames.at(i).m_playerName = std::make_shared<Text>(GridPosition(float(GRID_X::X7) + float(i % 2), 100.0f, float(GRID_Y::Y5) + float(floor(i / 2)), 50.0f), m_buttonTextFormat->GetFormat(), L"Player");
		m_playerNames.at(i).m_playerReady = std::make_shared<Checkbox>(GridPosition(float(GRID_X::X7) + float(i % 2), 100.0f, float(GRID_Y::Y5) + float(floor(i / 2)), 50.0f), m_buttonTextFormat->GetFormat(), L"Checkbox 1", 150.0f);
	}*/
	//For testing purpoise
	for (size_t i = 0; i < 8; i++)
	{
		float left = 780.f / 2.f;
		float right = left + 150.f;
		float top = 110.f;
		float bottom = 200.f;
		m_playerNames[i].m_playerName = std::make_shared<Text>/*-----*/(GridPosition(left + (float(i % 2) * 300.f), right + (float(i % 2) * 300.f), top + float(floor(i / 2) * 100.f), bottom + float(floor(i / 2) * 100.f)), m_buttonTextFormat, L"Open slot " + std::to_wstring(i));
		m_playerNames[i].m_playerReady = std::make_shared<Checkbox>/**/(GridPosition(left + 150.f + (float(i % 2) * 300.f), right + 30.f + (float(i % 2) * 300.f), top + float(floor(i / 2) * 100.f), bottom - 60.f + float(floor(i / 2) * 100.f)), m_buttonTextFormat, L"", 150.0f);
	}
	m_readyButton = std::make_shared<Button>(GridPosition(GRID_X::X10, 150.0f, 50.0f, GRID_Y::Y20), m_buttonTextFormat, L"READY", 10.0f);
}

void LobbyUIState::update(double dt)
{
	//TODO set lobby name
	//TODO get names and ready state, also make additional if necessary
	std::vector<ReadySet>* playerReadys = Client::getInstance()->getReadySet();
	for (size_t i = 0; i < playerReadys->size(); i++)
	{
		m_playerNames[i].m_playerName->changeText(playerReadys->at(i).name);
		m_playerNames[i].m_playerReady->changeCheckedStatus(playerReadys->at(i).readyState);

		if (playerReadys->at(i).playerId == Client::getInstance()->getId())
		{
			if (playerReadys->at(i).readyState)
			{
				m_readyButton->changeText(L"UNREADY");
			}
			else
			{
				m_readyButton->changeText(L"UNREADY");
			}
		}
	}

	if (m_backButton->checkMouseClick())
	{
		// Button was clicked!
		// Do an event here (in this case pop)
		Client::getInstance()->sendCommand("/leave");
		pop_one(false);
	}

	if (m_readyButton->checkMouseClick())
	{
		//Send ready check to internet
		Client::getInstance()->sendCommand("/ready");
	}
}

void LobbyUIState::draw()
{
}

void LobbyUIState::drawUI()
{
	Graphics::getInstance()->get2DRenderTarget()->BeginDraw();

	m_backButton->render();
	m_lobbyName->render();
	for (size_t i = 0; i < ARRAYSIZE(m_playerNames); i++)
	{
		m_playerNames[i].m_playerName->render();
		m_playerNames[i].m_playerReady->render();
	}
	m_readyButton->render();

	Graphics::getInstance()->get2DRenderTarget()->EndDraw();
}

void LobbyUIState::play()
{
}

void LobbyUIState::pause()
{
}

void LobbyUIState::restart()
{
}
