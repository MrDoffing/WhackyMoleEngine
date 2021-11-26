#include "pch.h"
#include "LobbyUIState.h"
#include "Client.h"
#include "States.h"
#include "GamePadHandler.h"
#include "Settings.h"

void LobbyUIState::nullifyPlayerNamesAndReady()
{
	for (size_t i = 0; i < ARRAYSIZE(m_playerNames); i++)
	{
		m_playerNames[i].m_playerReady->setText(L"Open slot");
		m_playerNames[i].m_playerReady->setCheckedStatus(false);
		m_playerNames[i].m_color->setColor(0xffffff);
	}
}

LobbyUIState::LobbyUIState() : StateItem("LobbyUIState")
{
	// Create the most common formats we will use
	std::shared_ptr<TextFormat> buttonFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	std::shared_ptr<TextFormat> titleTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 50.0f);
	std::shared_ptr<TextFormat> generalTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 25.0f);
	std::shared_ptr<TextFormat> optionsTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 20.0f);
	std::shared_ptr<TextFormat> rulesTextFormat = std::make_shared<TextFormat>(L"Blogger Sans", 18.0f);
	std::shared_ptr<TextFormat> sliderFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 10.0f);
	titleTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	generalTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	optionsTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	rulesTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);

	// Create button
	m_backButton = std::make_shared<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), buttonFormat, L"BACK", 10.0f);
	m_lobbyName = std::make_shared<Text>(GridPosition(GRID_X::X1, GRID_Y::Y1, 300.0f, 50.0f, GRID_POSITION_TYPE::TOP_LEFT), titleTextFormat, L"LOBBY " + std::to_wstring(Client::getInstance()->m_lobbyId));
	m_countDown = std::make_shared<Text>(GridPosition(GRID_X::X10, GRID_Y::Y16, 100.0f, 50.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, L"");

	m_nameInput = std::make_unique<Input>(GridPosition(GRID_X::X9, GRID_Y::Y17, 300.0f, 60.0f, GRID_POSITION_TYPE::CENTER), L"Player Name");

	std::shared_ptr<TextFormat> colorTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	std::shared_ptr<TextFormat> colorButtonFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 25.0f);
	colorTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);

	m_setColorText = std::make_shared<Text>(GridPosition(GRID_X::X17, GRID_Y(22), 300.0f, 30.0f, GRID_POSITION_TYPE::CENTER), colorTextFormat, L"Team:");
	m_toggleColorOptions = std::make_shared<Button>(GridPosition(GRID_X::X17, GRID_Y(22), 40.0f, 30.0f, GRID_POSITION_TYPE::CENTER), colorButtonFormat, L"", 10.0f);

	int offsetY = 0;
	int offsetX = 0;
	for (int i = 0; i < 8; i++)
	{
		if (i % 4 == 0)
			offsetY++;
		else
		{
			offsetX++;
			if (offsetX > 3)
				offsetX = 0;
		}
		m_colorOptions.push_back(std::make_shared<Button>(GridPosition(static_cast<GRID_X>(static_cast<int>(GRID_X::X17) + offsetX * 2), static_cast<GRID_Y>(static_cast<int>(GRID_Y(22)) - offsetY * 2), 40.0f, 30.0f, GRID_POSITION_TYPE::CENTER), colorButtonFormat, L"", 10.0f));
	}

	// Place out the player checkboxes, single coloumn
	int nameHeight = 0;
	int nameAllignment = 15;
	for (size_t i = 0; i < 8; i++)
	{
		m_playerNames[i].m_playerReady = std::make_shared<Checkbox>(GridPosition(GRID_X(nameAllignment), GRID_Y(nameHeight + (2 * i)), 25.0f, 25.0f, GRID_POSITION_TYPE::CENTER), generalTextFormat, L"Open slot " + std::to_wstring(i), 300.0f);

		std::shared_ptr<PlainSquare> newEntryColorLeft = std::make_unique<PlainSquare>(GridPosition(GRID_X(nameAllignment + 2), GRID_Y(nameHeight + (2 * i)), 25.0f, 25.0f, GRID_POSITION_TYPE::CENTER));
		newEntryColorLeft->setRoundness(5.0f);
		newEntryColorLeft->setOpacity(1.0f);
		newEntryColorLeft->setOutlineRender(true);
		newEntryColorLeft->setColor(0xffffff);
		m_playerNames[i].m_color = newEntryColorLeft;
	}

	m_readyButton = std::make_shared<Button>(GridPosition(GRID_X::X5, GRID_Y(22), 150.0f, 50.0f, GRID_POSITION_TYPE::CENTER), buttonFormat, L"READY", 10.0f);

	m_loadingText = std::make_unique<Text>(GridPosition(GRID_X::X10, GRID_Y::Y13, 300.0f, 50.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, L"Loading ...");
	m_loadingImage = std::make_unique<Image>(GridPosition(0.0f, (float)Graphics::getInstance()->getScreenSize().x, 0.0f, (float)Graphics::getInstance()->getScreenSize().y), L"Loading.png");

	//Options
	uint8_t sliderHeight = 22;
	uint8_t spacing = 4;
	for (size_t i = 0; i < GameRuleSliderTypes::SliderMax; i++)
	{
		m_gameRuleSliders[i].ruleSlider = std::make_shared<Slider>(GridPosition(GRID_X::X9, GRID_Y(sliderHeight - (spacing * i)), 150.0f, 20.0f, GRID_POSITION_TYPE::BOTTOM_LEFT), optionsTextFormat, sliderFormat, L"");
		m_gameRuleSliders[i].ruleDescriptor = std::make_shared<Text>(GridPosition(GRID_X::X6, GRID_Y(sliderHeight - (spacing * i)), 300.0f, 20.0f, GRID_POSITION_TYPE::BOTTOM_LEFT), optionsTextFormat, L"");
		m_gameRuleSliders[i].ruleExplainerButton = std::make_shared<Button>(GridPosition(GRID_X::X9, GRID_Y(sliderHeight - (spacing * i) + 2), 165.0f, 20.0f, GRID_POSITION_TYPE::BOTTOM_LEFT), buttonFormat, L"", 10.0f);
		m_gameRuleSliders[i].ruleExplainer = std::make_shared<Text>(GridPosition(GRID_X::X17, GRID_Y(sliderHeight - (spacing * i) + 1), 180.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_LEFT), rulesTextFormat, L"Explaination");
		m_gameRuleSliders[i].ruleExplainerBackground = std::make_shared<PlainSquare>(GridPosition(GRID_X::X17, GRID_Y(sliderHeight - (spacing * i) + 1), 160.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_LEFT));
	}

	m_gameRuleSliders[GameTime].ruleSlider->setSliderBoundries(1.f, 60.f);
	m_gameRuleSliders[GameTime].ruleSlider->setCurrentValue(m_standardGameTime);
	m_gameRuleSliders[GameTime].ruleDescriptor->setText(L"Game time");
	m_gameRuleSliders[GameTime].ruleExplainer->setText(L"Time limit of the match, in minutes");
	m_gameRuleSliders[GameTime].ruleExplainerBackground->setGridPosition(GridPosition(GRID_X::X17, GRID_Y(sliderHeight - (spacing * GameTime) + 1), 185.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_LEFT));
	m_gameRuleSliders[GameTime].ruleExplainerBackground->setOutlineRender(false);
	m_gameRuleSliders[GameTime].ruleExplainerBackground->setRoundness(5.0f);

	//m_gameRuleSliders[MineralDensity).ruleSlider->setSliderBoundries(4.f, 360.f);
	//m_gameRuleSliders[MineralDensity).ruleSlider->setCurrentValue(m_standardMineralDensity);
	//m_gameRuleSliders[MineralDensity).ruleDescriptor->setText(L"Mineral density");
	//m_gameRuleSliders[MineralDensity).ruleExplainer->setText(L"Number of minerals generated in the level per player");
	//m_gameRuleSliders[MineralDensity).ruleExplainerBackground->setGridPosition(GridPosition(GRID_X::X17, GRID_Y(sliderHeight - (spacing * MineralDensity)), 185.0f, 75.0f, GRID_POSITION_TYPE::BOTTOM_LEFT));
	//m_gameRuleSliders[MineralDensity).ruleExplainerBackground->setOutlineRender(false);
	//m_gameRuleSliders[MineralDensity).ruleExplainerBackground->setRoundness(5.0f);

	m_gameRuleSliders[PointsToWin].ruleSlider->setSliderBoundries(10.f, m_gameRuleSliders[MineralDensity].ruleSlider->getSliderValue() * 3);
	m_gameRuleSliders[PointsToWin].ruleSlider->setCurrentValue(m_standardPointsToWin);
	m_gameRuleSliders[PointsToWin].ruleDescriptor->setText(L"Points goal");
	m_gameRuleSliders[PointsToWin].ruleExplainer->setText(L"Number of banked minerals required to win");
	m_gameRuleSliders[PointsToWin].ruleExplainerBackground->setGridPosition(GridPosition(GRID_X::X17, GRID_Y(sliderHeight - (spacing * PointsToWin) + 1), 185.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_LEFT));
	m_gameRuleSliders[PointsToWin].ruleExplainerBackground->setOutlineRender(false);
	m_gameRuleSliders[PointsToWin].ruleExplainerBackground->setRoundness(5.0f);

	//m_gameRuleSliders[MapSize).ruleSlider->setSliderBoundries(3.f, 40.f);
	//m_gameRuleSliders[MapSize).ruleSlider->setCurrentValue(m_standardMapSize);
	//m_gameRuleSliders[MapSize).ruleDescriptor->setText(L"Map size");
	//m_gameRuleSliders[MapSize).ruleExplainer->setText(L"Size of the map, unkown measurement");
	//m_gameRuleSliders[MapSize).ruleExplainerBackground->setGridPosition(GridPosition(GRID_X::X17, GRID_Y(sliderHeight - (spacing * MapSize) + 1), 185.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_LEFT));
	//m_gameRuleSliders[MapSize).ruleExplainerBackground->setOutlineRender(false);
	//m_gameRuleSliders[MapSize).ruleExplainerBackground->setRoundness(5.0f);

	const float dropDownWidth = 150.f;
	const float dropDownHeight = 30.f;

	m_dropDownOptions[DropDownTypes::HotSpotFreq] = std::make_shared<DropDownSelection>(GridPosition(GRID_X::X9, GRID_Y(sliderHeight - (spacing * (SliderMax + HotSpotFreq))), dropDownWidth, dropDownHeight, GRID_POSITION_TYPE::BOTTOM_LEFT), optionsTextFormat, rulesTextFormat, L"Hotspot frequency", L"Medium");
	m_dropDownOptions[DropDownTypes::HotSpotFreq]->addDropDownOption(L"None", rulesTextFormat);
	m_dropDownOptions[DropDownTypes::HotSpotFreq]->addDropDownOption(L"Low", rulesTextFormat);
	m_dropDownOptions[DropDownTypes::HotSpotFreq]->addDropDownOption(L"Medium", rulesTextFormat);
	m_dropDownOptions[DropDownTypes::HotSpotFreq]->addDropDownOption(L"High", rulesTextFormat);
	m_dropDownOptions[DropDownTypes::HotSpotFreq]->addDropDownOption(L"Too high", rulesTextFormat);

	m_dropDownOptions[DropDownTypes::MapSize] = std::make_shared<DropDownSelection>(GridPosition(GRID_X::X9, GRID_Y(sliderHeight - (spacing * (SliderMax + MapSize))), dropDownWidth, dropDownHeight, GRID_POSITION_TYPE::BOTTOM_LEFT), optionsTextFormat, rulesTextFormat, L"Map size", L"Medium");
	m_dropDownOptions[DropDownTypes::MapSize]->addDropDownOption(L"Tiny", rulesTextFormat);
	m_dropDownOptions[DropDownTypes::MapSize]->addDropDownOption(L"Small", rulesTextFormat);
	m_dropDownOptions[DropDownTypes::MapSize]->addDropDownOption(L"Medium", rulesTextFormat);
	m_dropDownOptions[DropDownTypes::MapSize]->addDropDownOption(L"Large", rulesTextFormat);
	m_dropDownOptions[DropDownTypes::MapSize]->addDropDownOption(L"Huge", rulesTextFormat);

	m_dropDownOptions[DropDownTypes::MineralDensity] = std::make_shared<DropDownSelection>(GridPosition(GRID_X::X9, GRID_Y(sliderHeight - (spacing * (SliderMax + MineralDensity))), dropDownWidth, dropDownHeight, GRID_POSITION_TYPE::BOTTOM_LEFT), optionsTextFormat, rulesTextFormat, L"Mineral density", L"Medium");
	m_dropDownOptions[DropDownTypes::MineralDensity]->addDropDownOption(L"None", rulesTextFormat);
	m_dropDownOptions[DropDownTypes::MineralDensity]->addDropDownOption(L"Low", rulesTextFormat);
	m_dropDownOptions[DropDownTypes::MineralDensity]->addDropDownOption(L"Medium", rulesTextFormat);
	m_dropDownOptions[DropDownTypes::MineralDensity]->addDropDownOption(L"High", rulesTextFormat);
	m_dropDownOptions[DropDownTypes::MineralDensity]->addDropDownOption(L"Too high", rulesTextFormat);

	m_dropDownOptions[DropDownTypes::PowerUpFreq] = std::make_shared<DropDownSelection>(GridPosition(GRID_X::X9, GRID_Y(sliderHeight - (spacing * (SliderMax + PowerUpFreq))), dropDownWidth, dropDownHeight, GRID_POSITION_TYPE::BOTTOM_LEFT), optionsTextFormat, rulesTextFormat, L"Power up frequency", L"Medium");
	m_dropDownOptions[DropDownTypes::PowerUpFreq]->addDropDownOption(L"None", rulesTextFormat);
	m_dropDownOptions[DropDownTypes::PowerUpFreq]->addDropDownOption(L"Low", rulesTextFormat);
	m_dropDownOptions[DropDownTypes::PowerUpFreq]->addDropDownOption(L"Medium", rulesTextFormat);
	m_dropDownOptions[DropDownTypes::PowerUpFreq]->addDropDownOption(L"High", rulesTextFormat);
	m_dropDownOptions[DropDownTypes::PowerUpFreq]->addDropDownOption(L"Too high", rulesTextFormat);

	m_seedOption = std::make_shared<Text>(GridPosition(GRID_X::X20, GRID_Y::Y20, 300.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_LEFT), buttonFormat, L"Seed: :)");
	m_seedInput = std::make_unique<Input>(GridPosition(GRID_X::X20, GRID_Y::Y20, 300.0f, 60.0f, GRID_POSITION_TYPE::BOTTOM_LEFT), L"Seed input");

	m_teamsDescriptor = std::make_shared<Text>(GridPosition(GRID_X::X9, GRID_Y(sliderHeight - (spacing * GameRuleSliderTypes::SliderMax) + 1), 300.0f, 25.0f, GRID_POSITION_TYPE::BOTTOM_LEFT), optionsTextFormat, L"Teams: ");
	m_teamsCheck = std::make_shared<Checkbox>(GridPosition(GRID_X::X13, GRID_Y(sliderHeight - (spacing * GameRuleSliderTypes::SliderMax) + 1), 30.0f, 30.0f, GRID_POSITION_TYPE::BOTTOM_LEFT), optionsTextFormat, L"");
	m_resetOption = std::make_shared<Button>(GridPosition(GRID_X::X9, GRID_Y(sliderHeight - (spacing * GameRuleSliderTypes::SliderMax) - 2), 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_LEFT), buttonFormat, L"Reset");
}

void LobbyUIState::init()
{

}

void LobbyUIState::update(double dt)
{
	if (m_backButton->checkMouseClick() || GP::getInstance()->gamePadPressed(GamePadButton::B))
	{
		Client::getInstance()->leaveLobby();
		pop_one(false);
	}

	if (Client::getInstance()->m_disconnected)
		pop_one(false);

	m_background->setAbsolutePosition(0.0f, (float)Graphics::getInstance()->getScreenSize().x, 0.0f, (float)Graphics::getInstance()->getScreenSize().y);
	//TODO set lobby name
	//TODO get names and ready state, also make additional if necessary
	std::vector<ServerToClient::ReadySet>* playerReadys = &Client::getInstance()->m_readySet;
	nullifyPlayerNamesAndReady();
	for (size_t i = 0; i < playerReadys->size(); i++)
	{
		m_playerNames[i].m_playerReady->setText(playerReadys->at(i).name);
		m_playerNames[i].m_playerReady->setCheckedStatus(playerReadys->at(i).readyState);
		unsigned long temp = (((int)(playerReadys->at(i).color.x * 255) & 0xff) << 16) + (((int)(playerReadys->at(i).color.y * 255) & 0xff) << 8) + ((int)(playerReadys->at(i).color.z * 255) & 0xff);
		m_playerNames[i].m_color->setColor(temp);

		if (playerReadys->at(i).playerId == Client::getInstance()->m_clientId)
		{
			if (playerReadys->at(i).readyState)
			{
				m_readyButton->setText(L"UNREADY");
			}
			else
			{
				m_readyButton->setText(L"READY");
			}
		}
	}

	// Player uses widget to set thier name
	if (m_nameInput->checkInput((float)dt))
	{
		using convert_type = std::codecvt_utf8<wchar_t>;
		std::wstring_convert<convert_type, wchar_t> converter;
		Client::getInstance()->sendTCPData(ClientToServer::packageType::SetName, converter.to_bytes(m_nameInput->getInput()));
		Client::getInstance()->m_name = converter.to_bytes(m_nameInput->getInput());
		Settings::saveAllSettings();
	};

	//Get the options from the server
	NetShared::LobbySettings incomingLobbySettings = Client::getInstance()->m_lobbySettings;

	m_gameRuleSliders[GameTime].ruleSlider->setCurrentValue((float)incomingLobbySettings.gameTime);
	if (m_gameRuleSliders[MineralDensity].ruleSlider->getSliderValue() != (float)incomingLobbySettings.mineralDensity)
	{
		m_gameRuleSliders[PointsToWin].ruleSlider->setSliderBoundries(m_gameRuleSliders[PointsToWin].ruleSlider->getSliderMinValue(), min((float)incomingLobbySettings.mineralDensity * 3, 3600));
	}
	m_gameRuleSliders[MineralDensity].ruleSlider->setCurrentValue((float)incomingLobbySettings.mineralDensity);
	m_gameRuleSliders[PointsToWin].ruleSlider->setCurrentValue((float)incomingLobbySettings.pointsGoal);
	m_gameRuleSliders[MapSize].ruleSlider->setCurrentValue(incomingLobbySettings.mapsize);
	m_seedOption->setText(L"Seed: " + std::to_wstring(incomingLobbySettings.seed));
	m_teamsCheck->setCheckedStatus(incomingLobbySettings.teams);

	float3 color = Client::getInstance()->m_playerColor;
	unsigned long colorHex = (((int)(color.x * 255) & 0xff) << 16) + (((int)(color.y * 255) & 0xff) << 8) + ((int)(color.z * 255) & 0xff);
	unsigned long hoverHex = (((int)(color.x * 200) & 0xff) << 16) + (((int)(color.y * 200) & 0xff) << 8) + ((int)(color.z * 200) & 0xff);
	m_toggleColorOptions->setButtonColor(Color(colorHex, 1.0f), Color(hoverHex, 1.0f), Color(colorHex, 1.0f));

	if (Client::getInstance()->m_teams)
		m_setColorText->setText(L"Team:");
	else
		m_setColorText->setText(L"Color:");

	if (m_toggleColorOptions->checkMouseClick())
	{
		showColorOptions = !showColorOptions;
	}

	if (showColorOptions)
	{
		int nrOfOptions;

		if (Client::getInstance()->m_teams)
			nrOfOptions = 4;
		else
			nrOfOptions = (int)m_colorOptions.size();

		for (int i = 0; i < nrOfOptions; i++)
		{
			TeamColors col;
			float3 color = col.m_colorList[i];

			float colorMod = 1;

			if (!Client::getInstance()->m_teams)
			{
				std::vector<Enemy> enemies = Client::getInstance()->m_enemies;
				for (int j = 0; j < enemies.size(); j++)
					if (enemies.at(j).color == color || Client::getInstance()->m_playerColor == color)
						colorMod = 0.15f;
			}

			unsigned long colorHex = (((int)(color.x * 255 * colorMod) & 0xff) << 16) + (((int)(color.y * 255 * colorMod) & 0xff) << 8) + ((int)(color.z * 255 * colorMod) & 0xff);
			unsigned long hoverHex = (((int)(color.x * 200 * colorMod) & 0xff) << 16) + (((int)(color.y * 200 * colorMod) & 0xff) << 8) + ((int)(color.z * 200 * colorMod) & 0xff);
			m_colorOptions.at(i)->setButtonColor(Color(colorHex, 1.0f), Color(hoverHex, 1.0f), Color(colorHex, 1.0f));

			if (m_colorOptions.at(i)->checkMouseClick())
			{
				Client::getInstance()->changecolor(color);
				showColorOptions = !showColorOptions;
			}
		}
	}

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
		m_loadingImage->setAbsolutePosition(0.0f, (float)Graphics::getInstance()->getScreenSize().x, 0.0f, (float)Graphics::getInstance()->getScreenSize().y);
		m_countDown->setText((std::to_wstring(int(Client::getInstance()->m_matchStartTimer))));
	}
	else
	{
		Client::getInstance()->simpleImgui();
	}

	// -- Options --
	bool optionsChanged = false;
	//Cant change options after count down started
	if (!Client::getInstance()->m_countDownStarted)
	{
		if (m_resetOption->checkMouseClick())
		{
			m_gameRuleSliders[GameTime].ruleSlider->setCurrentValue(m_standardGameTime);
			m_gameRuleSliders[PointsToWin].ruleSlider->setCurrentValue(m_standardPointsToWin);
			m_teamsCheck->setCheckedStatus(false);

			Client::getInstance()->sendTCPData(ClientToServer::SetGameTime, int(m_gameRuleSliders[GameTime].ruleSlider->getSliderValue()));
			Client::getInstance()->sendTCPData(ClientToServer::SetPointsToWin, int(m_gameRuleSliders[PointsToWin].ruleSlider->getSliderValue()));
			Client::getInstance()->sendTCPData(ClientToServer::SetMineralDensity, int(m_gameRuleSliders[MineralDensity].ruleSlider->getSliderValue()));
			Client::getInstance()->sendTCPData(ClientToServer::SetMapSize, m_gameRuleSliders[MapSize].ruleSlider->getSliderValue());
			Client::getInstance()->sendTCPData(ClientToServer::SetTeams, false);

			optionsChanged = true;
		}

		if (m_gameRuleSliders[GameTime].ruleSlider->checkMouseHold())
		{
			Client::getInstance()->sendTCPData(ClientToServer::SetGameTime, int(m_gameRuleSliders[GameTime].ruleSlider->getSliderValue()));
			optionsChanged = true;
		}

		if (m_gameRuleSliders[PointsToWin].ruleSlider->checkMouseHold())
		{
			Client::getInstance()->sendTCPData(ClientToServer::SetPointsToWin, int(m_gameRuleSliders[PointsToWin].ruleSlider->getSliderValue()));
			optionsChanged = true;
		}

		if (m_dropDownOptions[MineralDensity]->checkMouseClick())
		{
			/*if (m_serverListDropDown->checkMouseClick())
	{
		for (int i = 0; i < m_serverList.size(); i++)
		{
			if (m_serverListDropDown->getSelectedTextOption() == m_serverList.at(i).m_name)
			{
				Client::getInstance()->setServerIP(m_serverList.at(i).m_ip);
				Client::getInstance()->m_serverName = m_serverList.at(i).m_name;
				Settings::saveAllSettings();
			}
		}
	}*/
			for (size_t i = 0; i < DropDownOptionsMax; i++)
			{
				m_dropDownOptions[i]->getSelectedTextOption() == L"?"; //You were here!
			}
			Client::getInstance()->sendTCPData(ClientToServer::SetMineralDensity, int(m_gameRuleSliders[MineralDensity].ruleSlider->getSliderValue()));
			optionsChanged = true;


			//Make sure the goal is reachable by mineralDensity * 3 >= pointsToWin
			m_gameRuleSliders[PointsToWin].ruleSlider->setSliderBoundries(m_gameRuleSliders[PointsToWin].ruleSlider->getSliderMinValue(), min(m_gameRuleSliders[MineralDensity].ruleSlider->getSliderValue() * 3, 3600));
			Client::getInstance()->sendTCPData(ClientToServer::SetPointsToWin, int(m_gameRuleSliders[PointsToWin].ruleSlider->getSliderValue()));

		}

		if (m_gameRuleSliders[MapSize].ruleSlider->checkMouseHold())
		{

			Client::getInstance()->sendTCPData(ClientToServer::SetMapSize, m_gameRuleSliders[MapSize].ruleSlider->getSliderValue());

			optionsChanged = true;
		}

		if (m_teamsCheck->checkIfMouseChecked())
		{
			Client::getInstance()->m_teams = true;
			Client::getInstance()->sendTCPData(ClientToServer::SetTeams, true);
			optionsChanged = true;
		}
		else if (m_teamsCheck->checkIfMouseUnchecked())
		{
			Client::getInstance()->m_teams = false;
			Client::getInstance()->sendTCPData(ClientToServer::SetTeams, false);
			optionsChanged = true;
		}
	}

	for (size_t i = 0; i < GameRuleSliderTypes::SliderMax; i++)
	{
		m_gameRuleSliders[i].ruleSlider->update();

		m_gameRuleSliders[i].ruleDescriptor->update();

		if (m_gameRuleSliders[i].ruleExplainerButton->checkMouseHover())
			m_gameRuleSliders[i].hovering = true;
		else
			m_gameRuleSliders[i].hovering = false;

		m_gameRuleSliders[i].ruleExplainerButton->update();

		if (m_gameRuleSliders[i].hovering)
		{
			m_gameRuleSliders[i].ruleExplainer->update();
		}
	}

	for (size_t i = 0; i < DropDownTypes::DropDownMax; i++)
	{
		m_dropDownOptions[i];
	}

	if (optionsChanged)
	{
		//Smooths out setting settings
		Client::getInstance()->setLobbySettings(
			(int)m_gameRuleSliders[GameTime].ruleSlider->getSliderValue(),
			(int)m_gameRuleSliders[PointsToWin].ruleSlider->getSliderValue(),
			(int)m_gameRuleSliders[MineralDensity].ruleSlider->getSliderValue(),
			m_gameRuleSliders[MapSize].ruleSlider->getSliderValue(),
			Client::getInstance()->m_lobbySettings.seed,
			Client::getInstance()->m_lobbySettings.teams
		);
	}

	m_gameRuleSliders[GameTime].ruleDescriptor->setText(L"Game time: " + std::to_wstring((UINT)m_gameRuleSliders[GameTime].ruleSlider->getSliderValue()) + L" min");
	m_gameRuleSliders[PointsToWin].ruleDescriptor->setText(L"Points to win: " + std::to_wstring((UINT)m_gameRuleSliders[PointsToWin].ruleSlider->getSliderValue()));

}

void LobbyUIState::draw()
{
}

void LobbyUIState::drawUI()
{
	Graphics2D::BeginDraw();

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
			m_nameInput->render();

			m_setColorText->render();
			m_toggleColorOptions->render();

			if (showColorOptions)
			{
				int nrOfOptions;

				if (Client::getInstance()->m_teams)
					nrOfOptions = 4;
				else
					nrOfOptions = (int)m_colorOptions.size();

				for (int i = 0; i < nrOfOptions; i++)
				{
					m_colorOptions.at(i)->render();
				}
			}
		}

		for (size_t i = 0; i < GameRuleSliderTypes::SliderMax; i++)
		{
			m_gameRuleSliders[i].ruleSlider->render();
			m_gameRuleSliders[i].ruleDescriptor->render();
			m_gameRuleSliders[i].ruleExplainerButton->render();
			if (m_gameRuleSliders[i].hovering)
			{
				m_gameRuleSliders[i].ruleExplainerBackground->render();
				m_gameRuleSliders[i].ruleExplainer->render();
			}
		}

		for (size_t i = 0; i < DropDownMax; i++)
		{
			m_dropDownOptions[i]->render();
		}

		m_resetOption->render();
		m_seedOption->render();
		m_seedInput->render();
		m_teamsCheck->render();
		m_teamsDescriptor->render();
	}
	if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE)
	{
		m_mouse.render();
	}

	Graphics2D::EndDraw();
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

	if (Client::getInstance()->m_gameOver && Client::getInstance()->m_playerStats.size() > 0)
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
