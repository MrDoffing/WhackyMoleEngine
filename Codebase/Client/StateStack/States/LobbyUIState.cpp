#include "pch.h"
#include "LobbyUIState.h"
#include "Client.h"
#include "States.h"

void LobbyUIState::nullifyPlayerNamesAndReady()
{
	for (size_t i = 0; i < ARRAYSIZE(m_playerNames); i++)
	{
		m_playerNames[i].m_playerName->changeText(L"Open slot");
		m_playerNames[i].m_playerReady->changeCheckedStatus(false);
	}
}

LobbyUIState::LobbyUIState() : StateItem("LobbyUIState")
{
	// Create the most common formats we will use
	std::shared_ptr<TextFormat> buttonFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	std::shared_ptr<TextFormat> titleTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 50.0f);
	std::shared_ptr<TextFormat> generalTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 20.0f);
	titleTextFormat->changeTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	generalTextFormat->changeTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);

	// Create button
	m_backButton = std::make_shared<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), buttonFormat, L"BACK", 10.0f);
	m_lobbyName = std::make_shared<Text>(GridPosition(GRID_X::X10, GRID_Y::Y1, 200.0f, 50.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, L"Lobby name");
	m_countDown = std::make_shared<Text>(GridPosition(GRID_X::X11, GRID_Y::Y11, 100.0f, 50.0f, GRID_POSITION_TYPE::CENTER), generalTextFormat, L"");

	//For testing purpoise
	for (size_t i = 0; i < 8; i += 2)
	{
		float left = 780.f / 2.f;
		float right = left + 150.f;
		float top = 110.f;
		float bottom = 200.f;
		m_playerNames[i].m_playerName = std::make_shared<Text>(GridPosition(left + (float(i % 2) * 300.f), right + (float(i % 2) * 300.f), top + float(floor(i / 2) * 100.f), bottom + float(floor(i / 2) * 100.f)), generalTextFormat, L"Open slot " + std::to_wstring(i));
		m_playerNames[i].m_playerReady = std::make_shared<Checkbox>(GridPosition(left + 150.f + (float(i % 2) * 300.f), right + 30.f + (float(i % 2) * 300.f), top + float(floor(i / 2) * 100.f), bottom - 60.f + float(floor(i / 2) * 100.f)), generalTextFormat, L"", 150.0f);
		//m_playerNames[i].m_playerName = std::make_shared<Text>(GridPosition(GRID_X::X8, GRID_Y::Y4, 100.0f, 50.0f, GRID_POSITION_TYPE::CENTER), generalTextFormat, L"Open slot " + std::to_wstring(i));
		//m_playerNames[i++].m_playerName = std::make_shared<Text>(GridPosition(GRID_X::X12, GRID_Y::Y11, 100.0f, 50.0f, GRID_POSITION_TYPE::CENTER), generalTextFormat, L"Open slot " + std::to_wstring(i));
		//m_playerNames[i].m_playerReady = std::make_shared<Checkbox>(GridPosition(GRID_X::X11, GRID_Y::Y4, 100.0f, 50.0f, GRID_POSITION_TYPE::CENTER), generalTextFormat, L"", 150.0f);
		//m_playerNames[i++].m_playerReady = std::make_shared<Checkbox>(GridPosition(GRID_X::X11, GRID_Y::Y11, 100.0f, 50.0f, GRID_POSITION_TYPE::CENTER), generalTextFormat, L"", 150.0f);
	}
	m_readyButton = std::make_shared<Button>(GridPosition(GRID_X::X10, GRID_Y::Y20, 150.0f, 50.0f, GRID_POSITION_TYPE::CENTER), buttonFormat, L"READY", 10.0f);
}

void LobbyUIState::init()
{

}

void LobbyUIState::update(double dt)
{
	//TODO set lobby name
	//TODO get names and ready state, also make additional if necessary
	std::vector<ReadySet>* playerReadys = Client::getInstance()->getReadySet();
	nullifyPlayerNamesAndReady();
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
				m_readyButton->changeText(L"READY");
			}
		}
	}

	if (m_backButton->checkMouseClick())
	{
		// Button was clicked!
		// Do an event here (in this case pop)
		Client::getInstance()->leaveLobby();
		pop_one(false);
	}

	if (m_readyButton->checkMouseClick())
	{
		//Send ready check to internet
		if (m_readyButton->getText() == L"READY")
		{
			Client::getInstance()->sendCommand("/ready");
		}
		else
		{
			Client::getInstance()->sendCommand("/unready");
		}
	}
	Client::getInstance()->updateCountDown(dt);
	if (Client::getInstance()->getCountDownStarted())
	{
		m_countDown->changeText(std::to_wstring(int(Client::getInstance()->getCountDownTimer())));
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

	if (Client::getInstance()->getCountDownStarted())
	{
		m_countDown->render();
	}

	Graphics::getInstance()->get2DRenderTarget()->EndDraw();
}

void LobbyUIState::play()
{
	IO::get()->setMouseModeAbsolute();
	Client::getInstance()->setNetworkActive(true);
	Client::getInstance()->resetReadySet();

	if (Client::getInstance()->getPostMatch())
	{
		push<ScoreUIState>();
	}

	Client::getInstance()->setGameOver(false);
}

void LobbyUIState::pause()
{
}

void LobbyUIState::restart()
{
}
