#include "pch.h"
#include "LobbyUIState.h"
#include "Client.h"
#include "States.h"
#include "GamePadHandler.h"
#include "Settings.h"
#include "Graphics.h"

void LobbyUIState::nullifyPlayerNamesAndReady()
{
	for (size_t i = 0; i < ARRAYSIZE(m_playerNames); i++)
	{
		m_playerNames[i].m_playerName->setText(L"----------");
		m_playerNames[i].m_playerReady->setCheckedStatus(false);
		m_playerNames[i].m_color->setButtonColor(Color(0xffffff, 1.0f), Color(0xffffff, 1.0f), Color(0xffffff, 1.0f));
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
			int steps = int(i) - m_flipThroughOptions[type]->vectorIndex;
			if (steps > 0)
			{
				for (size_t iSteps = 0; iSteps < steps; iSteps++)
				{
					m_flipThroughOptions[type]->flipRight();
				}
			}
			if (steps < 0)
			{
				for (size_t iSteps = 0; iSteps < abs(steps); iSteps++)
				{
					m_flipThroughOptions[type]->flipLeft();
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

void LobbyUIState::setColorSelectionSectionPosition(int playerListIndex)
{
	float itemHeight = 25;
	float itemStep = 25;
	float2 screenSize((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);
	// color selection
	{
		int playerRow = playerListIndex;
		float colorSectionPlayerOffset = 50 + 20 + itemHeight / 2 + playerRow * (itemHeight + itemStep);

		int colorCount = 8;
		int colorItemRowCount = 4;
		int colorItemColCount = colorCount / colorItemRowCount;
		float2 colorItemSize(40, 30);
		float2 colorItemStep(20, 20);
		float2 colorSectionPadding(20, 20);
		float2 colorSectionSize(colorItemRowCount * colorItemSize.x + (colorItemRowCount - 1) * colorItemStep.x + colorSectionPadding.x * 2, colorItemColCount * colorItemSize.y + (colorItemColCount - 1) * colorItemStep.y + colorSectionPadding.y * 2);
		float2 colorSectionPosition = m_playerListSectionPosition + float2(m_playerListSectionSize.x / 2 + 20, colorSectionPlayerOffset);
		{ // background
			float2 size = colorSectionSize;
			float2 pos = colorSectionPosition;
			m_colorSelectionSection->setGridPosition(GridPosition(pos.x, pos.x + size.x, pos.y - size.y / 2, pos.y + size.y / 2));
		}
		{ // colors
			float2 size = colorItemSize;
			float2 colorItemBasePos = colorSectionPosition + float2(colorSectionPadding.x + size.x / 2, -colorSectionSize.y / 2 + colorSectionPadding.y + size.y / 2);
			for (int i = 0; i < colorCount; i++)
			{
				int x = i % colorItemRowCount;
				int y = i / colorItemRowCount;
				float2 pos = colorItemBasePos + float2(x * (colorItemSize.x + colorItemStep.x), y * (colorItemSize.y + colorItemStep.y));
				m_colorOptions[i]->setGridPosition(GridPosition(pos.x - size.x / 2, pos.x + size.x / 2, pos.y - size.y / 2, pos.y + size.y / 2));
			}
		}
	}
}

void LobbyUIState::updatePlayerBackground(int clientId)
{
	// find index
	const std::vector<ServerToClient::ReadySet>& players = Client::getInstance()->m_readySet;
	int playerListIndex = -1;
	for (size_t i = 0; i < players.size(); i++)
	{
		if (players[i].playerId == clientId) {
			playerListIndex = (int)i;
			break;
		}
	}

	if (playerListIndex == -1) {
		m_playerListSection_playerBackground->setVisibility(false);
	}
	else {
		float itemHeight = 25;
		float itemStep = 25;
		float2 pos = float2(0, 50.f + 20 + itemHeight / 2);
		pos.y += (float)playerListIndex * (itemHeight + itemStep);
		m_playerListSection_playerBackground->setTranslation(pos);
		m_playerListSection_playerBackground->setVisibility(true);
	}
}

void LobbyUIState::updateSpectatorBackground(int clientId)
{
	// find index
	const std::vector<ServerToClient::LobbySpectator>& spectators = Client::getInstance()->m_lobbySpectators;
	int spectatorListIndex = -1;
	for (size_t i = 0; i < spectators.size(); i++)
	{
		if (spectators[i].playerId == clientId) {
			spectatorListIndex = (int)i;
			break;
		}
	}

	if (spectatorListIndex == -1) {
		m_playerQueueSection_spectatorBackground->setVisibility(false);
	}
	else {
		float itemHeight = 25;
		float itemStep = 25;
		float2 pos(0, 0);
		pos.y += spectatorListIndex * (itemStep + itemHeight);
		m_playerQueueSection_spectatorBackground->setTranslation(pos);
		m_playerQueueSection_spectatorBackground->setVisibility(true);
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

	m_countDownSound.createSound("countdown");
	m_countDownSound.setEffects(false);

	m_countDownEndSound.createSound("dogtoy");
	m_countDownEndSound.setEffects(false);

	// Create button
	m_backButton = std::make_shared<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), buttonFormat, L"BACK", 10.0f);
	m_lobbyName = std::make_shared<Text>(GridPosition(GRID_X::X10, GRID_Y::Y1, 300.0f, 50.0f, GRID_POSITION_TYPE::TOP), titleTextFormat, L"LOBBY " + std::to_wstring(Client::getInstance()->m_lobbyId));

	std::shared_ptr<TextFormat> colorTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	std::shared_ptr<TextFormat> colorButtonFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 25.0f);
	colorTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);

	m_loadingText = std::make_unique<Text>(GridPosition(GRID_X::X10, GRID_Y::Y13, 300.0f, 50.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, L"Loading ...");
	m_loadingImage = std::make_unique<Image>(GridPosition(0.0f, (float)Graphics::getInstance()->getScreenSize().x, 0.0f, (float)Graphics::getInstance()->getScreenSize().y), L"Loading.png");

	m_blackImage = std::make_unique<Image>(GridPosition(0.0f, (float)Graphics::getInstance()->getScreenSize().x, 0.0f, (float)Graphics::getInstance()->getScreenSize().y), L"Black.png");

	// - - Options - -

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

	// player list section
	float2 screenSize((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);
	{
		float itemHeight = 25;
		float itemStep = 25;
		m_playerListSectionPosition = float2(screenSize.x / 2, 200);
		m_playerListSectionSize = float2(400, 50 + 20 + MAX_PLAYER_COUNT * itemHeight + (MAX_PLAYER_COUNT - 1) * itemStep + 20);
		{ // main section
			float2 pos = m_playerListSectionPosition;
			m_playerListSection = std::make_shared<UIGroup>();
			m_playerListSection->setTranslation(pos);
		}
		{ // background
			float2 pos(0, 0);
			float2 size = m_playerListSectionSize;
			std::shared_ptr<PlainSquare> playerListBackground = std::make_unique<PlainSquare>(GridPosition(pos, size, HorAlign::Center, VerAlign::Top));
			m_playerListSection->addChild(playerListBackground);
			playerListBackground->setRoundness(5.0f);
			playerListBackground->setOpacity(0.5f);
			playerListBackground->setOutlineRender(true);
			playerListBackground->setColor(0x000000);
			playerListBackground->setOutlineColor(0xffffff);

		}
		{ // header background
			float2 pos(0, 0);
			float2 size(m_playerListSectionSize.x, 50);
			std::shared_ptr<PlainSquare> headerBackground = std::make_unique<PlainSquare>(GridPosition(pos, size, HorAlign::Center, VerAlign::Top));
			m_playerListSection->addChild(headerBackground);
			headerBackground->setRoundness(5.0f);
			headerBackground->setOpacity(1.0f);
			headerBackground->setOutlineRender(true);
			headerBackground->setColor(0x000000);
			headerBackground->setOutlineColor(0xffffff);
		}
		{ // player text
			float2 pos = float2(-m_playerListSectionSize.x / 2 + 20, 50.f / 2);
			float2 size(m_playerListSectionSize.x, 25);
			std::shared_ptr<Text> playerText = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), colorTextFormat, L"Players");
			m_playerListSection->addChild(playerText);
		}
		{ // teams checkbox
			float2 size(30, 30);
			float2 pos = float2(m_playerListSectionSize.x / 2 - size.x / 2 - 20, 50.f / 2);
			m_teamsCheck = std::make_shared<Checkbox>(GridPosition(pos, size, HorAlign::Center, VerAlign::Center), colorTextFormat, L"Teams:", 110);
			m_playerListSection->addChild(m_teamsCheck);
		}
		{ // players
			float2 listBeginPos = float2(0, 50.f + 20 + itemHeight / 2);
			{ // local client player background
				std::shared_ptr<UIGroup> playerBackground = std::make_shared<UIGroup>();
				playerBackground->setTranslation(listBeginPos);
				m_playerListSection->addChild(playerBackground);
				m_playerListSection_playerBackground = playerBackground;

				float2 size(m_playerListSectionSize.x, itemHeight * 2);
				float2 pos(0, 0);
				std::shared_ptr<PlainSquare> back1 = std::make_shared<PlainSquare>(GridPosition(pos, size));
				back1->setColor(Color(0xffffff, 0.2f));
				playerBackground->addChild(back1);
				std::shared_ptr<PlainSquare> back2 = std::make_shared<PlainSquare>(GridPosition(pos, size * float2(1.f, 0.8f)));
				back2->setColor(Color(0xffffff, 0.1f));
				playerBackground->addChild(back2);

				updatePlayerBackground(-1);
			}
			for (size_t i = 0; i < ARRAYSIZE(m_playerNames); i++)
			{
				float2 listPos = listBeginPos;
				listPos.y += i * (itemHeight + itemStep);
				{ // checkbox
					float2 size(itemHeight, itemHeight);
					float2 pos = listPos + float2(-m_playerListSectionSize.x / 2 + 20 + size.x / 2, 0);
					m_playerNames[i].m_playerReady = std::make_shared<Checkbox>(GridPosition(pos, size, HorAlign::Center, VerAlign::Center), generalTextFormat, L"");
					m_playerListSection->addChild(m_playerNames[i].m_playerReady);
				}
				{ // name
					float2 size(300, itemHeight);
					float2 pos = listPos + float2(-m_playerListSectionSize.x / 2 + 20 + itemHeight + 20 + size.x / 2, 0);
					m_playerNames[i].m_playerName = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Center, VerAlign::Center), generalTextFormat, L"");
					m_playerListSection->addChild(m_playerNames[i].m_playerName);
				}
				{ // color
					float2 size(itemHeight, itemHeight);
					float2 pos = listPos + float2(m_playerListSectionSize.x / 2 - 30 / 2 - 20, 0);
					std::shared_ptr<Button> newEntryColorLeft = std::make_unique<Button>(GridPosition(pos, size, HorAlign::Center, VerAlign::Center), buttonFormat, L"");
					newEntryColorLeft->setButtonColor(Color(0xffffff, 1.0f), Color(0xffffff, 1.0f), Color(0xffffff, 1.0f));
					newEntryColorLeft->setButtonOutlineColor(Color(0xffffff, 1.0f), Color(0xffffff, 1.0f), Color(0xffffff, 1.0f));
					newEntryColorLeft->setButtonOutlineThickness(2.5f);
					m_playerNames[i].m_color = newEntryColorLeft;
					m_playerListSection->addChild(m_playerNames[i].m_color);
				}
			}
		}
		{ // ready button
			float2 size(150, 50);
			float2 pos = float2(0, m_playerListSectionSize.y + size.y / 4);
			m_readyButton = std::make_shared<Button>(GridPosition(pos, size, HorAlign::Center, VerAlign::Center), buttonFormat, L"READY", 10.0f);
			m_playerListSection->addChild(m_readyButton);
			m_readyButton->setButtonColor(Color(0x000000, 1.0f), Color(0x202020, 1.0f), Color(0x404040, 1.0f));
			m_readyButton->setButtonOutlineColor(Color(0xffffff, 1.0f), Color(0xffffff, 1.0f), Color(0xffffff, 1.0f));
		}
		{ // countdown
			m_countDown = std::make_shared<Text>(GridPosition(float2(0, m_playerListSectionSize.y + 75), float2(100.0f, 50.0f)), titleTextFormat, L"");
			m_playerListSection->addChild(m_countDown);
		}
	}

	// player name input
	{
		float2 pos(screenSize.x / 2, screenSize.y - 50);
		float2 size(300, 60);
		m_nameInput = std::make_unique<Input>(GridPosition(pos, size, HorAlign::Center, VerAlign::Bottom), L"Player Name");
	}

	// color selection
	{
		{ // background
			m_colorSelectionSection = std::make_unique<PlainSquare>();
			m_colorSelectionSection->setRoundness(5.0f);
			m_colorSelectionSection->setOpacity(0.5f);
			m_colorSelectionSection->setOutlineRender(true);
			m_colorSelectionSection->setColor(0x000000);
			m_colorSelectionSection->setOutlineColor(0xffffff);
		}
		{ // colors
			int colorCount = 8;
			for (int i = 0; i < colorCount; i++)
				m_colorOptions.push_back(std::make_shared<Button>(GridPosition(), colorButtonFormat, L"", 10.0f));
		}
		setColorSelectionSectionPosition(0);
	}

	// Player Queue Section
	{
		float padding = 20;
		int nrOfItems = 7;
		float itemHeight = 25;
		float itemStep = 25;
		float2 headerSize(400, 50);
		float2 playerQueueSectionSize(400, headerSize.y + padding * 2 + nrOfItems * itemHeight + (nrOfItems - 1) * itemStep);
		{ // Main Section Group
			float2 pos(screenSize.x - playerQueueSectionSize.x / 2 - 50, playerQueueSectionSize.y / 2 + 50);
			m_playerQueueSection = std::make_shared<UIGroup>();
			m_playerQueueSection->setGridPosition(GridPosition(pos.x, pos.x, pos.y, pos.y));
			m_playerQueueSection->setTranslation(pos);
		}
		{ // background
			float2 size = playerQueueSectionSize;
			float2 pos(0, 0);
			std::shared_ptr<PlainSquare> shape = std::make_shared<PlainSquare>(GridPosition(pos.x - size.x / 2, pos.x + size.x / 2, pos.y - size.y / 2, pos.y + size.y / 2));
			m_playerQueueSection->addChild(shape);
			shape->setRoundness(5.0f);
			shape->setOpacity(0.5f);
			shape->setOutlineRender(true);
			shape->setColor(0x000000);
			shape->setOutlineColor(0xffffff);
		}
		{ // header background
			float2 size = headerSize;
			float2 pos(0, -playerQueueSectionSize.y / 2);
			std::shared_ptr<PlainSquare> shape = std::make_shared<PlainSquare>(GridPosition(pos, size, HorAlign::Center, VerAlign::Top));
			m_playerQueueSection->addChild(shape);
			shape->setRoundness(5.0f);
			shape->setOpacity(1.0f);
			shape->setOutlineRender(true);
			shape->setColor(0x000000);
			shape->setOutlineColor(0xffffff);
		}
		{ // header
			float2 size(300, 25);
			float2 pos(-playerQueueSectionSize.x / 2 + 20 + size.x / 2, -playerQueueSectionSize.y / 2 + headerSize.y / 2);
			std::shared_ptr<Text> shape = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Center, VerAlign::Center), colorTextFormat, L"Queue");
			m_playerQueueSection->addChild(shape);
		}
		{ // items
			float2 itemSize(300, itemHeight);
			float2 basePos(0, -playerQueueSectionSize.y / 2 + headerSize.y + padding + itemSize.y / 2);

			std::shared_ptr<UIGroup> contentSection = std::make_shared<UIGroup>();
			contentSection->setTranslation(basePos);
			m_playerQueueSection->addChild(contentSection);

			{ // local client player background
				std::shared_ptr<UIGroup> playerBackground = std::make_shared<UIGroup>();
				contentSection->addChild(playerBackground);
				m_playerQueueSection_spectatorBackground = playerBackground;

				float2 size(playerQueueSectionSize.x, itemHeight * 2);
				float2 pos(0, 0);
				std::shared_ptr<PlainSquare> back1 = std::make_shared<PlainSquare>(GridPosition(pos, size));
				back1->setColor(Color(0xffffff, 0.2f));
				playerBackground->addChild(back1);
				std::shared_ptr<PlainSquare> back2 = std::make_shared<PlainSquare>(GridPosition(pos, size * float2(1.f, 0.8f)));
				back2->setColor(Color(0xffffff, 0.1f));
				playerBackground->addChild(back2);

				updateSpectatorBackground(-1);
			}
			{ // items
				for (size_t i = 0; i < nrOfItems; i++)
				{
					float2 pos(-playerQueueSectionSize.x / 2 + padding, 0);
					pos.y += i * (itemStep + itemHeight);
					std::wstring str = std::to_wstring(i) + L". ------";
					std::shared_ptr<Text> shape = std::make_shared<Text>(GridPosition(pos, itemSize, HorAlign::Left, VerAlign::Center), generalTextFormat, str);
					contentSection->addChild(shape);
					m_spectatorsUITextList.push_back(shape);
				}
			}
		}
	}

	// Setup Tab Section
	{
		float2 sectionSize(400, screenSize.y);
		{ // Main Section Group
			float2 pos(0, 0);
			m_setupTabSection = std::make_shared<UIGroup>();
			m_setupTabSection->setTranslation(pos);
		}
		{ // background
			float2 size = sectionSize;
			float2 pos(0, 0);
			std::shared_ptr<PlainSquare> shape = std::make_shared<PlainSquare>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top));
			m_setupTabSection->addChild(shape);
			shape->setRoundness(5.0f);
			shape->setOpacity(0.5f);
			shape->setOutlineRender(false);
			shape->setColor(0x000000);
		}
		{ // tab button
			float2 size(130, 50);
			float2 pos(sectionSize.x, 80);
			std::shared_ptr<Button> shape = std::make_shared<Button>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top), buttonFormat, L"Setup");
			m_setupTabSection->addChild(shape);
			m_setupTabButton = shape;
			shape->setButtonColor(0x000000, 0x404040, 0x000000);
			shape->setButtonOutlineColor(0xffffff, 0xffffff, 0xffffff);
			shape->setButtonOutlineThickness(3);
		}
		{ // background edge
			float2 size(12, sectionSize.y + 10);
			float2 pos(sectionSize.x, 0);
			std::shared_ptr<PlainSquare> shape = std::make_shared<PlainSquare>(GridPosition(pos, size, HorAlign::Center, VerAlign::Top));
			m_setupTabSection->addChild(shape);
			shape->setRoundness(0.0f);
			shape->setOpacity(1.0f);
			shape->setOutlineRender(true);
			shape->setColor(0x000000);
			shape->setOutlineColor(0xffffff);
			shape->setOutlineSize(3);
		}
		{ // setup tab content
			std::shared_ptr<UIGroup> setupTabContent = std::make_shared<UIGroup>();
			setupTabContent->setTranslation(sectionSize / 2);
			m_setupTabSection->addChild(setupTabContent);
			{ // Game Sliders
				uint8_t sliderHeight = 22;
				uint8_t spacing = 75;
				int settingsAlignmentX = 6;
				for (size_t i = 0; i < GameRuleSliderTypes::SliderMax; i++)
				{
					m_gameRuleSliders[i] = std::make_shared<GameRuleSlider>();
					m_gameRuleSliders[i]->setTranslation(float2(0, -100 + spacing * (float)i));
					setupTabContent->addChild(m_gameRuleSliders[i]);
				}

				GameRuleSliderInfo slider_gameTime;
				slider_gameTime.sliderBoundaries = float2(1.f, 60.f);
				slider_gameTime.defaultValue = m_standardGameTime;
				slider_gameTime.title = L"Game time";
				slider_gameTime.description = L"Time limit of the match, in minutes";
				m_gameRuleSliders[GameTime]->set(slider_gameTime);

				GameRuleSliderInfo slider_pointsToWin;
				slider_pointsToWin.sliderBoundaries = float2(1.0f, 500.f);
				slider_pointsToWin.defaultValue = m_standardPointsToWin;
				slider_pointsToWin.title = L"Points goal";
				slider_pointsToWin.description = L"Number of banked minerals required to win";
				m_gameRuleSliders[PointsToWin]->set(slider_pointsToWin);

				GameRuleSliderInfo slider_WormCount;
				slider_WormCount.sliderBoundaries = float2(0.f, 5.f);
				slider_WormCount.defaultValue = (float)m_standardWormCount;
				slider_WormCount.title = L"Larry Count";
				slider_WormCount.description = L"Amount of Larrys that spawn for each player";
				m_gameRuleSliders[WormCount]->set(slider_WormCount);
			}
			{ // flipThroughOptions
				uint8_t spacing = 75;
				for (size_t i = 0; i < FlipThroughTypes::FlipThroughTypesMax; i++) {
					m_flipThroughOptions[i] = std::make_shared<FlipThroughOptions>();
					setupTabContent->addChild(m_flipThroughOptions[i]);
				}

				m_flipThroughOptions[FlipThroughTypes::MineralDensity]->setExplaination(L"Amount of minerals placed on the map. Scales with number of players & map size", 185, 90);
				m_flipThroughOptions[FlipThroughTypes::MapSize]->setExplaination(L"Size of map. Scales with number of players", 185, 50);
				m_flipThroughOptions[FlipThroughTypes::HotSpotFreq]->setExplaination(L"Spawn rate of mineral hot spots", 185, 50);
				m_flipThroughOptions[FlipThroughTypes::PowerUpFreq]->setExplaination(L"Spawn rate of power ups", 185, 25);

				for (size_t i = 0; i < FlipThroughTypes::FlipThroughTypesMax; i++)
				{
					m_flipThroughOptions[i]->setTranslation(float2(0, 170 + spacing * (float)i));
					//m_flipThroughOptions[i].move(settingsAlignmentX, sliderHeight - (spacing * (int(SliderMax) + int(i))));
					for (size_t j = 0; j < DropDownOptionsMax; j++)
					{
						m_flipThroughOptions[i]->optionStrings.push_back(m_dropDownTypeOptions[i][j]);
					}
					m_flipThroughOptions[i]->flipLeft();
					m_flipThroughOptions[i]->flipRight();
				}

				m_flipThroughOptions[MineralDensity]->optionTitle->setText(L"Minerals");
				m_flipThroughOptions[MapSize]->optionTitle->setText(L"Map size");
				m_flipThroughOptions[HotSpotFreq]->optionTitle->setText(L"Hot spots");
				m_flipThroughOptions[PowerUpFreq]->optionTitle->setText(L"Power ups");
			}
			{ // Seed
				{ // option
					float2 size(300, 50);
					float2 pos(0, -sectionSize.y / 2 + 50);
					m_seedOption = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Center, VerAlign::Top), buttonFormat, L"Seed: :)");
					setupTabContent->addChild(m_seedOption);
				}
				{ // input
					float2 size(150, 30);
					float2 pos(0, -sectionSize.y / 2 + 50 + 50);
					m_seedInput = std::make_shared<Input>(GridPosition(pos, size, HorAlign::Center, VerAlign::Top), L"Seed input", 0.75f);
					setupTabContent->addChild(m_seedInput);
					m_seedInput->setRenderLabel(false);
				}
			}
			{ // reset button
				float2 size(150, 50);
				float2 pos(0, sectionSize.y / 2 - 20);
				m_resetOption = std::make_shared<Button>(GridPosition(pos, size, HorAlign::Center, VerAlign::Bottom), buttonFormat, L"Reset");
				setupTabContent->addChild(m_resetOption);
			}
		}
	}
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
	// find local player index
	int localPlayerIndex = -1;
	for (size_t i = 0; i < playerReadys->size(); i++)
	{
		if (playerReadys->at(i).playerId == Client::getInstance()->m_clientId) {
			localPlayerIndex = (int)i;
			break;
		}
	}
	// update lobby player
	for (size_t i = 0; i < playerReadys->size(); i++)
	{
		m_playerNames[i].m_playerName->setText(playerReadys->at(i).name);
		m_playerNames[i].m_playerName->setColor((localPlayerIndex != -1 && localPlayerIndex == i) ? Color(0xf79617, 1.0f) : Color(0xffffff, 1.0f));
		m_playerNames[i].m_playerReady->setCheckedStatus(playerReadys->at(i).readyState);
		float3 color = playerReadys->at(i).color;
		float darkenFactor = 0.65f;
		unsigned long colorHex = (((int)(color.x * 255) & 0xff) << 16) + (((int)(color.y * 255) & 0xff) << 8) + ((int)(color.z * 255) & 0xff);
		unsigned long hoverHex = (((int)(color.x * 255 * darkenFactor) & 0xff) << 16) + (((int)(color.y * 255 * darkenFactor) & 0xff) << 8) + ((int)(color.z * 255 * darkenFactor) & 0xff);
		if (localPlayerIndex != -1 && localPlayerIndex == i) {
			m_playerNames[i].m_color->setButtonColor(Color(colorHex, 1.0f), Color(hoverHex, 1.0f), Color(colorHex, 1.0f));
			m_playerNames[i].m_color->setButtonOutlineColor(Color(0xffffff, 1.0f), Color(0xf79617, 1.0f), Color(0xffffff, 1.0f));
		}
		else {
			m_playerNames[i].m_color->setButtonColor(Color(colorHex, 1.0f), Color(colorHex, 1.0f), Color(colorHex, 1.0f));
		}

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
	// update ready button
	if (Client::getInstance()->m_clientType == ClientPlayerType::Player)
		m_readyButton->setVisibility(true);
	else
		m_readyButton->setVisibility(false);

	// update local spectator background
	updateSpectatorBackground(Client::getInstance()->m_clientId);

	// update local player background
	updatePlayerBackground(Client::getInstance()->m_clientId);

	// update lobby spectators
	const std::vector<ServerToClient::LobbySpectator>& lobbySpectators = Client::getInstance()->m_lobbySpectators;
	for (size_t i = 0; i < m_spectatorsUITextList.size(); i++)
	{
		Text* textElement = m_spectatorsUITextList[i].get();
		if (i < lobbySpectators.size()) {
			const ServerToClient::LobbySpectator& spectator = lobbySpectators[i];
			std::wstring str = std::to_wstring(i) + L". " + spectator.name;
			textElement->setText(str);
			bool localspectator = (lobbySpectators[i].playerId == Client::getInstance()->m_clientId);
			textElement->setColor(localspectator ? Color(0xf79617, 1.0f) : Color(0xffffff, 1.0f));
		}
		else {
			std::wstring str = std::to_wstring(i) + L". ------";
			textElement->setText(str);
			textElement->setColor(Color(0xffffff, 1.0f));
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

	m_gameRuleSliders[GameTime]->ruleSlider->setCurrentValue((float)incomingLobbySettings.gameTime);
	m_gameRuleSliders[PointsToWin]->ruleSlider->setCurrentValue((float)incomingLobbySettings.pointsGoal);
	m_gameRuleSliders[WormCount]->ruleSlider->setCurrentValue((float)incomingLobbySettings.wormCount);
	m_seedOption->setText(L"Seed: " + std::to_wstring(incomingLobbySettings.seed));
	m_teamsCheck->setCheckedStatus(incomingLobbySettings.teams);
	syncFlipThroughSetting(MineralDensity, incomingLobbySettings.mineralDensity);
	syncFlipThroughSetting(MapSize, int(incomingLobbySettings.mapsize));
	syncFlipThroughSetting(HotSpotFreq, incomingLobbySettings.hotSpotFrequency);
	syncFlipThroughSetting(PowerUpFreq, incomingLobbySettings.powerUpFrequency);

	float tempNrOfPlayers = Clamp(float(incomingLobbySettings.nrOfPlayers), 1.f, 8.f);

	//m_gameRuleSliders[PointsToWin].ruleSlider->setSliderBoundries(1.f, float(max(float(m_currentFlipThroughSetOption[MineralDensity] * m_currentFlipThroughSetOption[MapSize] / tempNrOfPlayers) * 1.2f, 10.f)));
	if (localPlayerIndex != -1) {
		// update color options
		if (m_playerNames[localPlayerIndex].m_color->checkMouseClick()) {
			showColorOptions = !showColorOptions;
			if (showColorOptions)
				setColorSelectionSectionPosition(localPlayerIndex);
		}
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
			float darkenFactor = 0.65f;
			unsigned long colorHex = (((int)(color.x * 255 * colorMod) & 0xff) << 16) + (((int)(color.y * 255 * colorMod) & 0xff) << 8) + ((int)(color.z * 255 * colorMod) & 0xff);
			unsigned long hoverHex = (((int)(color.x * 255 * darkenFactor * colorMod) & 0xff) << 16) + (((int)(color.y * 255 * darkenFactor * colorMod) & 0xff) << 8) + ((int)(color.z * 255 * darkenFactor * colorMod) & 0xff);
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
			m_countDown->setVisibility(true);
		}
	}
	else {
		m_countDown->setVisibility(false);
	}

	{ // setup tab interaction and animation
		float2 mp((float)IO::get()->getMouseCoordinates().x, (float)IO::get()->getMouseCoordinates().y);
		m_setupTab_isOpen = (mp.x > 0 && mp.x < 400); // if mouse within setting region
		//if (m_setupTabButton->checkMouseClick())
		//	m_setupTab_isOpen = !m_setupTab_isOpen;

		m_setupTab_anim_timer = Clamp(m_setupTab_anim_timer + (float)dt * (m_setupTab_isOpen ? 1.0f : -1.0f), 0.0f, m_setupTab_anim_duration);
		float anim = m_setupTab_anim_timer / m_setupTab_anim_duration;
		float intensity = 1.5f;
		float anim_f = 1 - pow(cos((anim + 1) * 3.1415f * 0.5f) + 1, intensity);
		float2 pos = m_setupTabSection->getTranslation();
		pos.x = Map(anim_f, 0, 1, -400, 0);
		m_setupTabSection->setTranslation(pos);
	}

	// -- Options --
	bool optionsChanged = false;

	//Cant change options after count down started
	if (Client::getInstance()->m_gameState == ClientGameState::lobby)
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

			m_gameRuleSliders[GameTime]->ruleSlider->setCurrentValue(m_standardGameTime);
			m_gameRuleSliders[PointsToWin]->ruleSlider->setCurrentValue(m_standardPointsToWin);
			m_gameRuleSliders[WormCount]->ruleSlider->setCurrentValue((float)m_standardWormCount);
			m_teamsCheck->setCheckedStatus(false);

			//Stream settings TODO:: ADD POWER UPS AND HOTSPOTS
			Client::getInstance()->sendTCPData(ClientToServer::SetGameTime, int(m_gameRuleSliders[GameTime]->ruleSlider->getSliderValue()));
			Client::getInstance()->sendTCPData(ClientToServer::SetPointsToWin, int(m_gameRuleSliders[PointsToWin]->ruleSlider->getSliderValue()));
			Client::getInstance()->sendTCPData(ClientToServer::SetWormCount, int(m_gameRuleSliders[WormCount]->ruleSlider->getSliderValue()));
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
		if (m_gameRuleSliders[GameTime]->ruleSlider->checkMouseHold())
		{
			Client::getInstance()->sendTCPData(ClientToServer::SetGameTime, int(m_gameRuleSliders[GameTime]->ruleSlider->getSliderValue()));
			optionsChanged = true;
		}

		//Points to win
		if (m_gameRuleSliders[PointsToWin]->ruleSlider->checkMouseHold())
		{
			Client::getInstance()->sendTCPData(ClientToServer::SetPointsToWin, int(m_gameRuleSliders[PointsToWin]->ruleSlider->getSliderValue()));
			optionsChanged = true;
		}

		//Worm Count
		if (m_gameRuleSliders[WormCount]->ruleSlider->checkMouseHold())
		{
			Client::getInstance()->sendTCPData(ClientToServer::SetWormCount, int(m_gameRuleSliders[WormCount]->ruleSlider->getSliderValue()));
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
			m_gameRuleSliders[i]->updateInteraction();

		// Update flip through
		for (size_t i = 0; i < FlipThroughTypesMax; i++)
		{
			if (m_flipThroughOptions[i]->updateInteraction())
			{
				optionsChanged = true;
				m_currentFlipThroughSetOption[i] = m_options[i][m_flipThroughOptions[i]->vectorIndex];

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
		Client::getInstance()->sendTCPData(ClientToServer::SetPointsToWin, int(m_gameRuleSliders[PointsToWin]->ruleSlider->getSliderValue()));

		//Smooths out setting settings
		Client::getInstance()->setLobbySettings(
			(int)m_gameRuleSliders[GameTime]->ruleSlider->getSliderValue(),
			(int)m_gameRuleSliders[PointsToWin]->ruleSlider->getSliderValue(),
			(int)m_gameRuleSliders[WormCount]->ruleSlider->getSliderValue(),
			m_currentFlipThroughSetOption[MineralDensity],
			(float)m_currentFlipThroughSetOption[MapSize],
			Client::getInstance()->m_lobbySettings.seed,
			Client::getInstance()->m_lobbySettings.teams
		);
	}

	m_gameRuleSliders[GameTime]->ruleDescriptor->setText(L"Game time: " + std::to_wstring((UINT)m_gameRuleSliders[GameTime]->ruleSlider->getSliderValue()) + L" min");
	m_gameRuleSliders[PointsToWin]->ruleDescriptor->setText(L"Points to win: " + std::to_wstring((UINT)m_gameRuleSliders[PointsToWin]->ruleSlider->getSliderValue()));
	m_gameRuleSliders[WormCount]->ruleDescriptor->setText(L"Larry Count: " + std::to_wstring((UINT)m_gameRuleSliders[WormCount]->ruleSlider->getSliderValue()));

}

void LobbyUIState::draw()
{
}

void LobbyUIState::drawUI()
{
	Graphics2D::BeginDraw();

	m_background->render();

	m_playerListSection->render();

	m_backButton->render();

	m_lobbyName->render();

	if (Client::getInstance()->m_gameState == ClientGameState::countdown || Client::getInstance()->m_gameState == ClientGameState::loadingGame)
	{

	}
	else
	{
		m_nameInput->render();

		if (showColorOptions)
		{
			m_colorSelectionSection->render();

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

	m_playerQueueSection->render(D2D1::Matrix3x2F::Identity());


	//Render options
	m_setupTabSection->render(D2D1::Matrix3x2F::Identity());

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
