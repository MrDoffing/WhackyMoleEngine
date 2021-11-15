#include "pch.h"
#include "LobbyUIState.h"
#include "Client.h"
#include "States.h"

void LobbyUIState::nullifyPlayerNamesAndReady()
{
	for (size_t i = 0; i < ARRAYSIZE(m_playerNames); i++)
	{
		m_playerNames[i].m_playerReady->changeText(L"Open slot");
		m_playerNames[i].m_playerReady->changeCheckedStatus(false);
		m_playerNames[i].m_color->changeColor(0xffffff);
	}
}

LobbyUIState::LobbyUIState() : StateItem("LobbyUIState")
{
	// Create the most common formats we will use
	std::shared_ptr<TextFormat> buttonFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	std::shared_ptr<TextFormat> titleTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 50.0f);
	std::shared_ptr<TextFormat> generalTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 25.0f);
	std::shared_ptr<TextFormat> optionsTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 20.0f);
	std::shared_ptr<TextFormat> sliderFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 10.0f);
	titleTextFormat->changeTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	generalTextFormat->changeTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	optionsTextFormat->changeTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
	// Create button
	m_backButton = std::make_shared<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), buttonFormat, L"BACK", 10.0f);
	m_lobbyName = std::make_shared<Text>(GridPosition(GRID_X::X10, GRID_Y::Y1, 300.0f, 50.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, L"LOBBY " + std::to_wstring(Client::getInstance()->m_lobbyId));
	m_countDown = std::make_shared<Text>(GridPosition(GRID_X::X10, GRID_Y::Y16, 100.0f, 50.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, L"");

	// Place out the player checkboxes
	for (size_t i = 0; i < 8; i = i + 2)
	{
		float startingRow = 4;
		GRID_Y row = static_cast<GRID_Y>(startingRow + i);
		m_playerNames[i].m_playerReady = std::make_shared<Checkbox>(GridPosition(GRID_X::X4, row, 25.0f, 25.0f, GRID_POSITION_TYPE::CENTER), generalTextFormat, L"Open slot " + std::to_wstring(i), 200.0f);
		m_playerNames[i + 1].m_playerReady = std::make_shared<Checkbox>(GridPosition(GRID_X::X18, row, 25.0f, 25.0f, GRID_POSITION_TYPE::CENTER), generalTextFormat, L"Open slot " + std::to_wstring(i), 200.0f);

		std::shared_ptr<PlainSquare> newEntryColorLeft = std::make_unique<PlainSquare>(GridPosition(GRID_X::X6, row, 25.0f, 25.0f, GRID_POSITION_TYPE::CENTER));
		newEntryColorLeft->changeRoundness(5.0f);
		newEntryColorLeft->changeOpacity(1.0f);
		newEntryColorLeft->toggleOutline(true);
		newEntryColorLeft->changeColor(0xffffff);
		m_playerNames[i].m_color = newEntryColorLeft;

		std::shared_ptr<PlainSquare> newEntryColorRight = std::make_unique<PlainSquare>(GridPosition(GRID_X::X20, row, 25.0f, 25.0f, GRID_POSITION_TYPE::CENTER));
		newEntryColorRight->changeRoundness(5.0f);
		newEntryColorRight->changeOpacity(1.0f);
		newEntryColorRight->toggleOutline(true);
		newEntryColorRight->changeColor(true);
		newEntryColorRight->changeColor(0xffffff);
		m_playerNames[i + 1].m_color = newEntryColorRight;
	}
	m_readyButton = std::make_shared<Button>(GridPosition(GRID_X::X10, GRID_Y::Y20, 150.0f, 50.0f, GRID_POSITION_TYPE::CENTER), buttonFormat, L"READY", 10.0f);

	m_loadingText = std::make_unique<Text>(GridPosition(GRID_X::X10, GRID_Y::Y13, 300.0f, 50.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, L"Loading ...");
	m_loadingImage = std::make_unique<Image>(GridPosition(0.0f, (float)Graphics::getInstance()->getScreenSize().x, 0.0f, (float)Graphics::getInstance()->getScreenSize().y), L"Loading.png");

	//Options
	uint8_t sliderHeight = 10;
	m_seedOption = std::make_shared<Text>(GridPosition(GRID_X::X1, (GRID_Y)(sliderHeight + 2), 300.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_LEFT), buttonFormat, L"Seed: :)");
	m_gameTimeOption = std::make_shared<Slider>(GridPosition(GRID_X::X9, (GRID_Y)sliderHeight, 150.0f, 20.0f, GRID_POSITION_TYPE::BOTTOM_LEFT), optionsTextFormat, sliderFormat, L"Game time", 1.0f, 60.f, m_standardGameTime);
	m_pointsToWinOption = std::make_shared<Slider>(GridPosition(GRID_X::X9, (GRID_Y)(sliderHeight - 2), 150.0f, 20.0f, GRID_POSITION_TYPE::BOTTOM_LEFT), optionsTextFormat, sliderFormat, L"Points To Win", 10.f, 1000.f, m_standardPointsToWin);
	m_mineralDensityOption = std::make_shared<Slider>(GridPosition(GRID_X::X9, (GRID_Y)(sliderHeight - 4), 150.0f, 20.0f, GRID_POSITION_TYPE::BOTTOM_LEFT), optionsTextFormat, sliderFormat, L"Mineral Density", 1.0f, 360.f, m_standardMineralDensity);
	m_mapSizeOption = std::make_shared<Slider>(GridPosition(GRID_X::X9, (GRID_Y)(sliderHeight - 6), 150.0f, 20.0f, GRID_POSITION_TYPE::BOTTOM_LEFT), optionsTextFormat, sliderFormat, L"Map size", 3.f, 40.f, m_standardMapSize);
	m_teamsCheck = std::make_shared<Checkbox>(GridPosition(GRID_X::X13, (GRID_Y)(sliderHeight - 9), 30.0f, 30.0f, GRID_POSITION_TYPE::BOTTOM_LEFT), optionsTextFormat, L"Teams");
	m_resetOption = std::make_shared<Button>(GridPosition(GRID_X::X1, (GRID_Y)(sliderHeight - 9), 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_LEFT), buttonFormat, L"Reset");
}

void LobbyUIState::init()
{

}

void LobbyUIState::update(double dt)
{
	m_background->setPosition(0.0f, (float)Graphics::getInstance()->getScreenSize().x, 0.0f, (float)Graphics::getInstance()->getScreenSize().y);
	//TODO set lobby name
	//TODO get names and ready state, also make additional if necessary
	std::vector<ServerToClient::ReadySet>* playerReadys = &Client::getInstance()->m_readySet;
	nullifyPlayerNamesAndReady();
	for (size_t i = 0; i < playerReadys->size(); i++)
	{
		//m_playerNames[i].m_playerName->changeText(playerReadys->at(i).name);
		m_playerNames[i].m_playerReady->changeText(playerReadys->at(i).name);
		m_playerNames[i].m_playerReady->changeCheckedStatus(playerReadys->at(i).readyState);
		unsigned long temp = (((int)(playerReadys->at(i).color.x * 255) & 0xff) << 16) + (((int)(playerReadys->at(i).color.y * 255) & 0xff) << 8) + ((int)(playerReadys->at(i).color.z * 255) & 0xff);
		m_playerNames[i].m_color->changeColor(temp);

		if (playerReadys->at(i).playerId == Client::getInstance()->m_clientId)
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

	//Get the options from the server
	NetShared::LobbySettings incomingLobbySettings = Client::getInstance()->m_lobbySettings;
	m_gameTimeOption->changeCurrentValue((float)incomingLobbySettings.gameTime);
	m_pointsToWinOption->changeCurrentValue((float)incomingLobbySettings.pointsGoal);
	m_mineralDensityOption->changeCurrentValue((float)incomingLobbySettings.mineralDensity);
	m_mapSizeOption->changeCurrentValue(incomingLobbySettings.mapsize);
	m_seedOption->changeText(L"Seed: " + std::to_wstring(incomingLobbySettings.seed));
	m_teamsCheck->changeCheckedStatus(incomingLobbySettings.teams);

	if (m_backButton->checkMouseClick())
	{
		// Button was clicked!
		// Do an event here (in this case pop)
		Client::getInstance()->leaveLobby();
		pop_one(false);
	}

	if (Client::getInstance()->m_networkActive && !Client::getInstance()->m_connected)
		pop_one(false);

	if (m_readyButton->checkMouseClick())
	{
		//Send ready check to internet
		if (m_readyButton->getText() == L"READY")
		{
			Client::getInstance()->setReady(true);
		}
		else
		{
			Client::getInstance()->setReady(false);
		}
	}
	Client::getInstance()->updateCountDown(dt);
	if (Client::getInstance()->m_countDownStarted)
	{
		m_loadingImage->setPosition(0.0f, (float)Graphics::getInstance()->getScreenSize().x, 0.0f, (float)Graphics::getInstance()->getScreenSize().y);
		m_countDown->changeText(std::to_wstring(int(Client::getInstance()->m_matchStartTimer)));
	}
	else
	{
		Client::getInstance()->simpleImgui();
	}

	//Options
	bool optionsChanged = false;
	if (m_resetOption->checkMouseClick())
	{
		m_gameTimeOption->changeCurrentValue(m_standardGameTime);
		m_pointsToWinOption->changeCurrentValue(m_standardPointsToWin);
		m_mineralDensityOption->changeCurrentValue(m_standardMineralDensity);
		m_mapSizeOption->changeCurrentValue(m_standardMapSize);
		m_teamsCheck->changeCheckedStatus(false);

		Client::getInstance()->sendTCPData(ClientToServer::SetGameTime, int(m_gameTimeOption->getSliderValue()));
		Client::getInstance()->sendTCPData(ClientToServer::SetPointsToWin, int(m_pointsToWinOption->getSliderValue()));
		Client::getInstance()->sendTCPData(ClientToServer::SetMineralDensity, int(m_mineralDensityOption->getSliderValue()));
		Client::getInstance()->sendTCPData(ClientToServer::SetMapSize, m_mapSizeOption->getSliderValue());
		Client::getInstance()->sendTCPData(ClientToServer::SetTeams, false);

		optionsChanged = true;
	}
	if (m_gameTimeOption->checkMouseHold())
	{
		Client::getInstance()->sendTCPData(ClientToServer::SetGameTime, int(m_gameTimeOption->getSliderValue()));
		optionsChanged = true;
	}
	m_gameTimeOption->update();

	if (m_pointsToWinOption->checkMouseHold())
	{
		Client::getInstance()->sendTCPData(ClientToServer::SetPointsToWin, int(m_pointsToWinOption->getSliderValue()));
		optionsChanged = true;
	}
	m_pointsToWinOption->update();

	if (m_mineralDensityOption->checkMouseHold())
	{
		Client::getInstance()->sendTCPData(ClientToServer::SetMineralDensity, int(m_mineralDensityOption->getSliderValue()));
		optionsChanged = true;

		//Make sure the goal is reachable by mineralDensity * 8 >= pointsToWin
	}
	m_mineralDensityOption->update();

	if (m_mapSizeOption->checkMouseHold())
	{

		Client::getInstance()->sendTCPData(ClientToServer::SetMapSize, m_mapSizeOption->getSliderValue());

		optionsChanged = true;
	}
	m_mapSizeOption->update();

	if (m_teamsCheck->checkIfMouseChecked())
	{
		Client::getInstance()->sendTCPData(ClientToServer::SetTeams, true);
		optionsChanged = true;
	}
	else if(m_teamsCheck->checkIfMouseUnchecked())
	{
		Client::getInstance()->sendTCPData(ClientToServer::SetTeams, false);
		optionsChanged = true;
	}
	m_teamsCheck->update();

	if (optionsChanged)
	{
		//Smooths out setting settings
		Client::getInstance()->setLobbySettings(
			(int)m_gameTimeOption->getSliderValue(),
			(int)m_pointsToWinOption->getSliderValue(),
			(int)m_mineralDensityOption->getSliderValue(),
			m_mapSizeOption->getSliderValue(),
			Client::getInstance()->m_lobbySettings.seed,
			Client::getInstance()->m_lobbySettings.teams
		);
	}
}

void LobbyUIState::draw()
{
}

void LobbyUIState::drawUI()
{
	Graphics::getInstance()->get2DRenderTarget()->BeginDraw();
	if (Client::getInstance()->m_countDownStarted && Client::getInstance()->m_matchStartTimer < 1.0 && !Client::getInstance()->m_gameOver)
	{
		IO::get()->setMouseModeRelative();
		m_loadingImage->render();
		m_loadingText->render();
	}
	else
	{
		m_background->render();

		m_backButton->render();
		m_lobbyName->render();
		for (size_t i = 0; i < ARRAYSIZE(m_playerNames); i++)
		{
			//m_playerNames[i].m_playerName->render();
			m_playerNames[i].m_playerReady->render();
			m_playerNames[i].m_color->render();
		}

		if (Client::getInstance()->m_countDownStarted)
		{
			m_countDown->render();
		}
		else
		{
			m_readyButton->render();
		}

		m_gameTimeOption->render();
		m_pointsToWinOption->render();
		m_mineralDensityOption->render();
		m_mapSizeOption->render();
		m_resetOption->render();
		m_seedOption->render();
		m_teamsCheck->render();
	}
	if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE)
	{
		m_mouse.render();
	}
	Graphics::getInstance()->get2DRenderTarget()->EndDraw();
}

void LobbyUIState::play()
{
	if (Client::getInstance()->m_lobbyId == UINT8_MAX)
	{
		pop_one(false);
	}
	m_background = std::make_unique<Image>(GridPosition(0.0f, (float)Graphics::getInstance()->getScreenSize().x, 0.0f, (float)Graphics::getInstance()->getScreenSize().y), L"mine.png");
	IO::get()->setMouseModeAbsolute();
	Client::getInstance()->m_networkActive = true;
	Client::getInstance()->resetReadySet();

	if (Client::getInstance()->m_gameOver && !Client::getInstance()->isScoreBoardEmpty())
	{
		push<ScoreUIState>();
	}
}

void LobbyUIState::pause()
{
	m_background.reset();
}

void LobbyUIState::restart()
{
}
