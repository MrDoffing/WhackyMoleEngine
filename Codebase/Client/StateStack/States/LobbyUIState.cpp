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

void LobbyUIState::syncFlipThroughSetting(FlipThroughTypes type, int newSetting)
{
	m_currentFlipThroughSetOption[type] = newSetting;
	for (size_t i = 0; i < DropDownOptionsMax; i++)
	{
		if (m_options[type][i] == newSetting)
		{
			//Figure out how many times we need to flip right
			int steps = int(i) - m_flipThroughOptions[type].vectorIndex;
			if (steps > 0)
			{
				for (size_t iSteps = 0; iSteps < steps; iSteps++)
				{
					m_flipThroughOptions[type].flipRight();
				}
			}
			if (steps < 0)
			{
				for (size_t iSteps = 0; iSteps < abs(steps); iSteps++)
				{
					m_flipThroughOptions[type].flipLeft();
				}
			}
		}
	}
}

bool LobbyUIState::isNumber(const std::wstring& str)
{
	bool isNumber = true;

	isNumber = !str.empty();

	if (isNumber)
	{
		for (size_t i = 0; i < str.size(); i++)
		{
			isNumber = std::isdigit(str.at(i));

			if (!isNumber)
			{
				break;
			}
		}
	}

	return isNumber;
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

	m_countDownSound.createSound("countdown");
	m_countDownSound.setEffects(false);

	m_countDownEndSound.createSound("dogtoy");
	m_countDownEndSound.setEffects(false);

	// Create button
	m_backButton = std::make_shared<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), buttonFormat, L"BACK", 10.0f);
	m_showSettings = std::make_shared<Button>(GridPosition(GRID_X::X8, GRID_Y::Y1, 240.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), buttonFormat, L"SHOW OPTIONS", 10.0f);
	m_lobbyName = std::make_shared<Text>(GridPosition(GRID_X::X10, GRID_Y::Y1, 300.0f, 50.0f, GRID_POSITION_TYPE::TOP), titleTextFormat, L"LOBBY " + std::to_wstring(Client::getInstance()->m_lobbyId));
	m_countDown = std::make_shared<Text>(GridPosition(GRID_X::X10, GRID_Y::Y16, 100.0f, 50.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, L"");

	m_nameInput = std::make_unique<Input>(GridPosition(GRID_X::X8, GRID_Y::Y17, 300.0f, 60.0f, GRID_POSITION_TYPE::CENTER), L"Player Name");

	std::shared_ptr<TextFormat> colorTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	std::shared_ptr<TextFormat> colorButtonFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 25.0f);
	colorTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);

	m_teamsDescriptor = std::make_shared<Text>(GridPosition(GRID_X::X17, GRID_Y(22), 300.0f, 25.0f, GRID_POSITION_TYPE::CENTER), colorTextFormat, L"Teams: ");
	m_teamsCheck = std::make_shared<Checkbox>(GridPosition(GRID_X::X17, GRID_Y(22), 30.0f, 30.0f, GRID_POSITION_TYPE::CENTER), colorTextFormat, L"");

	m_setColorText = std::make_shared<Text>(GridPosition(GRID_X::X17, GRID_Y(20), 300.0f, 30.0f, GRID_POSITION_TYPE::CENTER), colorTextFormat, L"Team:");
	m_toggleColorOptions = std::make_shared<Button>(GridPosition(GRID_X::X17, GRID_Y(20), 40.0f, 30.0f, GRID_POSITION_TYPE::CENTER), colorButtonFormat, L"", 10.0f);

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
		m_colorOptions.push_back(std::make_shared<Button>(GridPosition(static_cast<GRID_X>(static_cast<int>(GRID_X::X17) + offsetX * 2), static_cast<GRID_Y>(static_cast<int>(GRID_Y(20)) - offsetY * 2), 40.0f, 30.0f, GRID_POSITION_TYPE::CENTER), colorButtonFormat, L"", 10.0f));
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

	m_blackImage = std::make_unique<Image>(GridPosition(0.0f, (float)Graphics::getInstance()->getScreenSize().x, 0.0f, (float)Graphics::getInstance()->getScreenSize().y), L"Black.png");

	// - - Options - -

	//Sliders
	uint8_t sliderHeight = 22;
	uint8_t spacing = 3;
	int settingsAlignmentX = 6;
	for (size_t i = 0; i < GameRuleSliderTypes::SliderMax; i++)
	{
		m_gameRuleSliders[i].ruleSlider = std::make_shared<Slider>(GridPosition(GRID_X(settingsAlignmentX), GRID_Y(sliderHeight - (spacing * i)), 150.0f, 20.0f, GRID_POSITION_TYPE::BOTTOM_LEFT), optionsTextFormat, sliderFormat, L"");
		m_gameRuleSliders[i].ruleDescriptor = std::make_shared<Text>(GridPosition(GRID_X(settingsAlignmentX), GRID_Y(sliderHeight - (spacing * i) + 1), 300.0f, 20.0f, GRID_POSITION_TYPE::BOTTOM_LEFT), optionsTextFormat, L"");
		m_gameRuleSliders[i].ruleExplainerButton = std::make_shared<Button>(GridPosition(GRID_X(settingsAlignmentX), GRID_Y(sliderHeight - (spacing * i) + 1), 165.0f, 20.0f, GRID_POSITION_TYPE::BOTTOM_LEFT), buttonFormat, L"", 10.0f);
		m_gameRuleSliders[i].ruleExplainer = std::make_shared<Text>(GridPosition(GRID_X(settingsAlignmentX + 8), GRID_Y(sliderHeight - (spacing * i) + 1), 180.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_LEFT), rulesTextFormat, L"Explaination");
		m_gameRuleSliders[i].ruleExplainerBackground = std::make_shared<PlainSquare>(GridPosition(GRID_X(settingsAlignmentX + 8), GRID_Y(sliderHeight - (spacing * i) + 1), 160.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_LEFT));
		m_gameRuleSliders[i].ruleSlider->setShowHoverText(false);
	}

	m_gameRuleSliders[GameTime].ruleSlider->setSliderBoundries(1.f, 60.f);
	m_gameRuleSliders[GameTime].ruleSlider->setCurrentValue(m_standardGameTime);
	m_gameRuleSliders[GameTime].ruleDescriptor->setText(L"Game time");
	m_gameRuleSliders[GameTime].ruleExplainer->setText(L"Time limit of the match, in minutes");
	m_gameRuleSliders[GameTime].ruleExplainerBackground->setGridPosition(GridPosition(GRID_X(settingsAlignmentX + 8), GRID_Y(sliderHeight - (spacing * GameTime) + 1), 185.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_LEFT));
	m_gameRuleSliders[GameTime].ruleExplainerBackground->setOutlineRender(false);
	m_gameRuleSliders[GameTime].ruleExplainerBackground->setRoundness(5.0f);

	m_gameRuleSliders[PointsToWin].ruleSlider->setSliderBoundries(10.f, 360.f);
	m_gameRuleSliders[PointsToWin].ruleSlider->setCurrentValue(m_standardPointsToWin);
	m_gameRuleSliders[PointsToWin].ruleDescriptor->setText(L"Points goal");
	m_gameRuleSliders[PointsToWin].ruleExplainer->setText(L"Number of banked minerals required to win");
	m_gameRuleSliders[PointsToWin].ruleExplainerBackground->setGridPosition(GridPosition(GRID_X(settingsAlignmentX + 8), GRID_Y(sliderHeight - (spacing * PointsToWin) + 1), 185.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_LEFT));
	m_gameRuleSliders[PointsToWin].ruleExplainerBackground->setOutlineRender(false);
	m_gameRuleSliders[PointsToWin].ruleExplainerBackground->setRoundness(5.0f);
	m_gameRuleSliders[PointsToWin].ruleSlider->setSliderBoundries(1.0f, 500.f);

	m_gameRuleSliders[WormCount].ruleSlider->setSliderBoundries(0.f, 5.f);
	m_gameRuleSliders[WormCount].ruleSlider->setCurrentValue((float)m_standardWormCount);
	m_gameRuleSliders[WormCount].ruleDescriptor->setText(L"Larry Count");
	m_gameRuleSliders[WormCount].ruleExplainer->setText(L"Amount of Larrys that spawn for each player");
	m_gameRuleSliders[WormCount].ruleExplainerBackground->setGridPosition(GridPosition(GRID_X(settingsAlignmentX + 8), GRID_Y(sliderHeight - (spacing * WormCount) + 1), 185.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_LEFT));
	m_gameRuleSliders[WormCount].ruleExplainerBackground->setOutlineRender(false);
	m_gameRuleSliders[WormCount].ruleExplainerBackground->setRoundness(5.0f);

	//Flip through options

	m_dropDownTypeOptions[MineralDensity][0] = L"None";
	m_dropDownTypeOptions[MineralDensity][1] = L"Low";
	m_dropDownTypeOptions[MineralDensity][2] = L"Medium";
	m_dropDownTypeOptions[MineralDensity][3] = L"High";
	m_dropDownTypeOptions[MineralDensity][4] = L"Too high";

	m_dropDownTypeOptions[MapSize][0] = L"Tiny";
	m_dropDownTypeOptions[MapSize][1] = L"Small";
	m_dropDownTypeOptions[MapSize][2] = L"Medium";
	m_dropDownTypeOptions[MapSize][3] = L"Large";
	m_dropDownTypeOptions[MapSize][4] = L"Too big";

	m_dropDownTypeOptions[HotSpotFreq][0] = L"None";
	m_dropDownTypeOptions[HotSpotFreq][1] = L"Low";
	m_dropDownTypeOptions[HotSpotFreq][2] = L"Medium";
	m_dropDownTypeOptions[HotSpotFreq][3] = L"High";
	m_dropDownTypeOptions[HotSpotFreq][4] = L"Too high";

	m_dropDownTypeOptions[PowerUpFreq][0] = L"None";
	m_dropDownTypeOptions[PowerUpFreq][1] = L"Low";
	m_dropDownTypeOptions[PowerUpFreq][2] = L"Medium";
	m_dropDownTypeOptions[PowerUpFreq][3] = L"High";
	m_dropDownTypeOptions[PowerUpFreq][4] = L"Too high";

	m_flipThroughOptions[FlipThroughTypes::MineralDensity].setExplaination(L"Amount of minerals placed on the map. Scales with number of players & map size", 185, 90);
	m_flipThroughOptions[FlipThroughTypes::MapSize].setExplaination(L"Size of map. Scales with number of players", 185, 50);
	m_flipThroughOptions[FlipThroughTypes::HotSpotFreq].setExplaination(L"Spawn rate of mineral hot spots", 185, 50);
	m_flipThroughOptions[FlipThroughTypes::PowerUpFreq].setExplaination(L"Spawn rate of power ups", 185, 25);

	for (size_t i = 0; i < FlipThroughTypes::FlipThroughTypesMax; i++)
	{
		m_flipThroughOptions[i].move(settingsAlignmentX, sliderHeight - (spacing * (int(SliderMax) + int(i))));
		for (size_t j = 0; j < DropDownOptionsMax; j++)
		{
			m_flipThroughOptions[i].optionStrings.push_back(m_dropDownTypeOptions[i][j]);
		}
		m_flipThroughOptions[i].flipLeft();
		m_flipThroughOptions[i].flipRight();
	}

	m_flipThroughOptions[MineralDensity].optionTitle->setText(L"Minerals");
	m_flipThroughOptions[MapSize].optionTitle->setText(L"Map size");
	m_flipThroughOptions[HotSpotFreq].optionTitle->setText(L"Hot spots");
	m_flipThroughOptions[PowerUpFreq].optionTitle->setText(L"Power ups");

	m_seedOption = std::make_shared<Text>(GridPosition(GRID_X(settingsAlignmentX - 3), GRID_Y::Y2, 300.0f, 50.0f, GRID_POSITION_TYPE::TOP_LEFT), buttonFormat, L"Seed: :)");
	m_seedInput = std::make_unique<Input>(GridPosition(GRID_X(settingsAlignmentX), GRID_Y::Y4, 150.0f, 30.0f, GRID_POSITION_TYPE::TOP_LEFT), L"Seed input", 0.75f);
	m_seedInput->setRenderLabel(false);

	m_resetOption = std::make_shared<Button>(GridPosition(GRID_X(settingsAlignmentX), GRID_Y(sliderHeight - (spacing * (int(SliderMax) + int(FlipThroughTypesMax)))), 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_LEFT), buttonFormat, L"Reset");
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

	if (Client::getInstance()->m_gameState == ClientGameState::disconnected || Client::getInstance()->m_gameState == ClientGameState::offline)
		pop_one(false);

	if (Client::getInstance()->m_gameState == ClientGameState::scoreboard && Client::getInstance()->m_playerStats.size() > 0)
		push<ScoreUIState>();

	if (m_showSettings->checkMouseClick())
	{
		m_showLobbySettings = !m_showLobbySettings;

		if (m_showLobbySettings)
			m_showSettings->setText(L"HIDE OPTIONS");
		else
			m_showSettings->setText(L"SHOW OPTIONS");
	}

	float x = (float)Graphics::getInstance()->getClientSize().x;
	float y = (float)Graphics::getInstance()->getClientSize().y;
	if (x * 9.0f / 16.0f > y)
		y = x * 9.0f / 16.0f;
	else
		x = y * 16.0f / 9.0f;
	m_background->setAbsolutePosition(0.0f, x, 0.0f, y);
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
	m_gameRuleSliders[PointsToWin].ruleSlider->setCurrentValue((float)incomingLobbySettings.pointsGoal);
	m_gameRuleSliders[WormCount].ruleSlider->setCurrentValue((float)incomingLobbySettings.wormCount);
	m_seedOption->setText(L"Seed: " + std::to_wstring(incomingLobbySettings.seed));
	m_teamsCheck->setCheckedStatus(incomingLobbySettings.teams);
	syncFlipThroughSetting(MineralDensity, incomingLobbySettings.mineralDensity);
	syncFlipThroughSetting(MapSize, int(incomingLobbySettings.mapsize));
	syncFlipThroughSetting(HotSpotFreq, incomingLobbySettings.hotSpotFrequency);
	syncFlipThroughSetting(PowerUpFreq, incomingLobbySettings.powerUpFrequency);

	float tempNrOfPlayers = Clamp(float(incomingLobbySettings.nrOfPlayers), 1.f, 8.f);

	//m_gameRuleSliders[PointsToWin].ruleSlider->setSliderBoundries(1.f, float(max(float(m_currentFlipThroughSetOption[MineralDensity] * m_currentFlipThroughSetOption[MapSize] / tempNrOfPlayers) * 1.2f, 10.f)));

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
	if (Client::getInstance()->updateCountDown(dt)) {
		m_number = int(std::ceil(Client::getInstance()->c_matchStartTimerStartValue + 1));
	}

	if (Client::getInstance()->m_gameState == ClientGameState::countdown)
	{
		float x = (float)Graphics::getInstance()->getClientSize().x;
		float y = (float)Graphics::getInstance()->getClientSize().y;
		x = y * 16.0f / 9.0f;
		float xLeft = (float(Graphics::getInstance()->getClientSize().x) - x) * 0.5f;
		m_loadingImage->setAbsolutePosition(xLeft, xLeft + x, 0.0f, y);

		if (m_number > int(std::ceil(Client::getInstance()->m_matchStartTimer)))
		{
			m_number = int(std::ceil(Client::getInstance()->m_matchStartTimer));
			if (m_number > 1)
			{
				m_countDownSound.play();
			}
			else
			{
				m_countDownEndSound.play();
			}
			m_countDown->setText((std::to_wstring(m_number - 1)));
		}
	}

	// -- Options --
	bool optionsChanged = false;

	//Cant change options after count down started
	if (Client::getInstance()->m_gameState == ClientGameState::lobby && m_showLobbySettings)
	{
		//Reset button
		if (m_resetOption->checkMouseClick())
		{
			//Set standard settings
			for (size_t i = 0; i < FlipThroughTypesMax; i++)
			{
				m_currentFlipThroughSetOption[i] = m_options[i][2];
				syncFlipThroughSetting(FlipThroughTypes(i), m_currentFlipThroughSetOption[i]);
			}

			m_gameRuleSliders[GameTime].ruleSlider->setCurrentValue(m_standardGameTime);
			m_gameRuleSliders[PointsToWin].ruleSlider->setCurrentValue(m_standardPointsToWin);
			m_gameRuleSliders[WormCount].ruleSlider->setCurrentValue((float)m_standardWormCount);
			m_teamsCheck->setCheckedStatus(false);

			//Stream settings TODO:: ADD POWER UPS AND HOTSPOTS
			Client::getInstance()->sendTCPData(ClientToServer::SetGameTime, int(m_gameRuleSliders[GameTime].ruleSlider->getSliderValue()));
			Client::getInstance()->sendTCPData(ClientToServer::SetPointsToWin, int(m_gameRuleSliders[PointsToWin].ruleSlider->getSliderValue()));
			Client::getInstance()->sendTCPData(ClientToServer::SetWormCount, int(m_gameRuleSliders[WormCount].ruleSlider->getSliderValue()));
			Client::getInstance()->sendTCPData(ClientToServer::SetMineralDensity, m_currentFlipThroughSetOption[MineralDensity]);
			Client::getInstance()->sendTCPData(ClientToServer::SetMapSize, float(m_currentFlipThroughSetOption[MapSize]));
			Client::getInstance()->sendTCPData(ClientToServer::SetHotSpotFrequency, m_currentFlipThroughSetOption[HotSpotFreq]);
			Client::getInstance()->sendTCPData(ClientToServer::SetPowerUpFrequency, m_currentFlipThroughSetOption[PowerUpFreq]);
			Client::getInstance()->sendTCPData(ClientToServer::SetTeams, false);

			optionsChanged = true;
		}

		//Seed input
		if (m_seedInput->checkInput((float)dt))
		{

			if (isNumber(m_seedInput->getInput()))
			{
				int input = -1;
				try
				{
					throw stoi(m_seedInput->getInput());
				}
				catch (const std::exception&)
				{
					m_seedInput->setError(L"Invalid number");
				}
				catch (int i)
				{
					input = i;
				}

				if (input > 0 && input <= MAXINT32)
				{
					Client::getInstance()->sendTCPData(ClientToServer::packageType::SetSeed, input);
					optionsChanged = true;
				}
				else
				{
					m_seedInput->setError(L"Invalid number");
				}
			}
			else
			{
				m_seedInput->setError(L"Please enter a number");
			}
		};

		//Game time
		if (m_gameRuleSliders[GameTime].ruleSlider->checkMouseHold())
		{
			Client::getInstance()->sendTCPData(ClientToServer::SetGameTime, int(m_gameRuleSliders[GameTime].ruleSlider->getSliderValue()));
			optionsChanged = true;
		}

		//Points to win
		if (m_gameRuleSliders[PointsToWin].ruleSlider->checkMouseHold())
		{
			Client::getInstance()->sendTCPData(ClientToServer::SetPointsToWin, int(m_gameRuleSliders[PointsToWin].ruleSlider->getSliderValue()));
			optionsChanged = true;
		}

		//Worm Count
		if (m_gameRuleSliders[WormCount].ruleSlider->checkMouseHold())
		{
			Client::getInstance()->sendTCPData(ClientToServer::SetWormCount, int(m_gameRuleSliders[WormCount].ruleSlider->getSliderValue()));
			optionsChanged = true;
		}

		//Teams toggle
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

		// Update flip through

		for (size_t i = 0; i < FlipThroughTypesMax; i++)
		{
			if (m_flipThroughOptions[i].update())
			{
				optionsChanged = true;
				m_currentFlipThroughSetOption[i] = m_options[i][m_flipThroughOptions[i].vectorIndex];

				switch (i)
				{
				case MineralDensity:
					Client::getInstance()->sendTCPData(ClientToServer::SetMineralDensity, m_currentFlipThroughSetOption[MineralDensity]);
					break;
				case MapSize:
					Client::getInstance()->sendTCPData(ClientToServer::SetMapSize, float(m_currentFlipThroughSetOption[MapSize]));
					break;
				case HotSpotFreq:
					Client::getInstance()->sendTCPData(ClientToServer::SetHotSpotFrequency, m_currentFlipThroughSetOption[HotSpotFreq]);
					break;
				case PowerUpFreq:
					Client::getInstance()->sendTCPData(ClientToServer::SetPowerUpFrequency, m_currentFlipThroughSetOption[PowerUpFreq]);
					break;
				default:
					break;
				}
			}
		}
	}
	if (optionsChanged)
	{
		//Set upper limit for score goal
		//m_gameRuleSliders[PointsToWin].ruleSlider->setSliderBoundries(1.f, float(max(float(m_currentFlipThroughSetOption[MineralDensity] * m_currentFlipThroughSetOption[MapSize] / tempNrOfPlayers) * 1.2f, 10.f)));
		Client::getInstance()->sendTCPData(ClientToServer::SetPointsToWin, int(m_gameRuleSliders[PointsToWin].ruleSlider->getSliderValue()));

		//Smooths out setting settings
		Client::getInstance()->setLobbySettings(
			(int)m_gameRuleSliders[GameTime].ruleSlider->getSliderValue(),
			(int)m_gameRuleSliders[PointsToWin].ruleSlider->getSliderValue(),
			(int)m_gameRuleSliders[WormCount].ruleSlider->getSliderValue(),
			m_currentFlipThroughSetOption[MineralDensity],
			(float)m_currentFlipThroughSetOption[MapSize],
			Client::getInstance()->m_lobbySettings.seed,
			Client::getInstance()->m_lobbySettings.teams
		);
	}

	m_gameRuleSliders[GameTime].ruleDescriptor->setText(L"Game time: " + std::to_wstring((UINT)m_gameRuleSliders[GameTime].ruleSlider->getSliderValue()) + L" min");
	m_gameRuleSliders[PointsToWin].ruleDescriptor->setText(L"Points to win: " + std::to_wstring((UINT)m_gameRuleSliders[PointsToWin].ruleSlider->getSliderValue()));
	m_gameRuleSliders[WormCount].ruleDescriptor->setText(L"Larry Count: " + std::to_wstring((UINT)m_gameRuleSliders[WormCount].ruleSlider->getSliderValue()));

}

void LobbyUIState::draw()
{
}

void LobbyUIState::drawUI()
{
	Graphics2D::BeginDraw();

	m_background->render();


	m_backButton->render();
	m_showSettings->render();
	m_lobbyName->render();
	for (size_t i = 0; i < ARRAYSIZE(m_playerNames); i++)
	{
		m_playerNames[i].m_playerReady->render();
		m_playerNames[i].m_color->render();
	}

	if (Client::getInstance()->m_gameState == ClientGameState::countdown || Client::getInstance()->m_gameState == ClientGameState::loadingGame)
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

		m_teamsCheck->render();
		m_teamsDescriptor->render();
	}

	//Render options
	if (m_showLobbySettings)
	{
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

		for (size_t i = 0; i < FlipThroughTypesMax; i++)
		{
			m_flipThroughOptions[i].render();
		}

		m_resetOption->render();
		m_seedOption->render();
		m_seedInput->render();
	}

	if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE)
	{
		m_mouse.render();
	}

	//Screen fade for countdown
	if (Client::getInstance()->m_gameState == ClientGameState::countdown || Client::getInstance()->m_gameState == ClientGameState::loadingGame)
	{
		float x = (float)Graphics::getInstance()->getClientSize().x;
		float y = (float)Graphics::getInstance()->getClientSize().y;
		m_blackImage->setAbsolutePosition(0.0f, x, 0.0f, y);
		m_blackImage->setOpacity((1.5f - (float)Client::getInstance()->m_matchStartTimer) / 1.25f);
		m_blackImage->render();
	}

	Graphics2D::EndDraw();
}

void LobbyUIState::play()
{
	/*if (Client::getInstance()->m_lobbyId == UINT8_MAX)
	{
		pop_one(false);
	}*/
	m_background = std::make_unique<Image>(GridPosition(0.0f, (float)Graphics::getInstance()->getScreenSize().x, 0.0f, (float)Graphics::getInstance()->getScreenSize().y), L"mine.png");
	IO::get()->setMouseModeAbsolute();
	Client::getInstance()->m_networkActive = true;
	Client::getInstance()->resetReadySet();

	/*if (Client::getInstance()->m_gameState == ClientGameState::scoreboard && Client::getInstance()->m_playerStats.size() > 0)
	{
		push<ScoreUIState>();
	}*/
}

void LobbyUIState::pause()
{
	m_background.reset();
}

void LobbyUIState::restart()
{
}
