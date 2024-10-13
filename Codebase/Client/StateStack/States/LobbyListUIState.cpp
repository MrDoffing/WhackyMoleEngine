#include "pch.h"
#include "LobbyListUIState.h"
#include "Client.h"
#include "States.h"
#include "GamePadHandler.h"
#include <algorithm> // transform wstring to lowercase

bool LobbyListUIState::checkForSubString(std::wstring mainStr, std::wstring subStr, bool caseSensitive)
{
	if (subStr.length() == 0 || mainStr.length() == 0)
		return false;
	if (subStr.length() > mainStr.length())
		return false;
	// to lower case
	if (!caseSensitive) {
		std::transform(mainStr.begin(), mainStr.end(), mainStr.begin(), ::tolower);
		std::transform(subStr.begin(), subStr.end(), subStr.begin(), ::tolower);
	}
	// check sub string
	size_t checkSteps = (mainStr.length() - subStr.length()) + 1;
	for (size_t i = 0; i < checkSteps; i++)
	{
		std::wstring subMain = mainStr.substr(i, subStr.length());
		if (subMain == subStr) {
			return true; // found sub string
		}
	}

	return false; // didnt find a matching sub string
}

void LobbyListUIState::updateLobbyListItems()
{
	const std::vector<NetShared::LobbyInfo>& lobbiesInfo = Client::getInstance()->m_lobbies;

	// remember selected lobby id
	int selectedLobbyIndex = m_serverList_scrollableList->getSelectedIndex();
	LobbyID selectedLobbyId = LOBBY_ID_NULL;
	if (selectedLobbyIndex != -1)
		selectedLobbyId = m_lobbyListItems[selectedLobbyIndex]->getlobbyInfo().lobbyId;

	m_lobbyListItems.clear();
	m_serverList_scrollableList->clearItems();
	m_lobbyListItems.reserve(lobbiesInfo.size());

	for (size_t i = 0; i < lobbiesInfo.size(); i++) {
		const NetShared::LobbyInfo& lobbyInfo = lobbiesInfo[i];
		// Check filter
		bool add = true;
		// check name (if search string is not empty -> only show matched server names)
		if (m_lobbyFilterSettings.nameSearch.length() > 0 && lobbyInfo.name.length() > 0) {
			if (!checkForSubString(lobbyInfo.name, m_lobbyFilterSettings.nameSearch, false)) {
				add = false;
			}
		}

		// check custom (true -> accepts all, false -> hide lobbies with unlocked settings)
		if (!m_lobbyFilterSettings.showCustom && !lobbyInfo.lockedSettings) {
			add = false;
		}

		// check open (true -> hide full and ongoing lobbies )
		if (m_lobbyFilterSettings.showOpen && (lobbyInfo.nrOfPlayers >= lobbyInfo.nrOfMaxPlayers || !lobbyInfo.inLobby)) {
			add = false;
		}

		// check gamemode (show lobbies with the same gamemode) (GameModeType::None is interpreted as show all lobbies)
		if (m_lobbyFilterSettings.gamemode != GameModeType::None && lobbyInfo.gamemode != m_lobbyFilterSettings.gamemode) {
			add = false;
		}

		// Add item
		if (add) {
			m_lobbyListItems.push_back(std::make_shared<LobbyListItem>());
			m_serverList_scrollableList->addItem(m_lobbyListItems.back());
			m_lobbyListItems.back()->set(lobbyInfo);
		}
	}

	// update list selection to point at previous lobby id
	if (selectedLobbyId != LOBBY_ID_NULL) {
		for (size_t i = 0; i < m_lobbyListItems.size(); i++)
		{
			if (m_lobbyListItems[i]->getlobbyInfo().lobbyId == selectedLobbyId) {
				m_serverList_scrollableList->setSelectedIndex((int)i);
				break;
			}
		}
	}
	else {
		m_serverList_scrollableList->setSelectedIndex(-1); // reset selection
	}
}

LobbyListUIState::LobbyListUIState() : StateItem("LobbyListUIState")
{
	std::shared_ptr<TextFormat> mainTitleTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 60.0f);
	std::shared_ptr<TextFormat> descriptiveTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 25.0f);
	descriptiveTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	descriptiveTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	std::shared_ptr<TextFormat> smallDescriptiveTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 20.0f);
	smallDescriptiveTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	smallDescriptiveTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	m_buttonTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	m_generalTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	m_generalTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	m_generalTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	m_backButton = std::make_shared<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), m_buttonTextFormat, L"BACK", 10.0f);

	// default settings
	std::string name = Client::getInstance()->m_name;
	std::wstring lobbyName = L"";
	if (name.size() > 0)
		lobbyName = L"Lobby " + std::wstring(name.begin(), name.end());
	m_lobbyCreationInfo.name = lobbyName;
	m_lobbyCreationInfo.playerCapacity = MAX_PLAYER_COUNT;
	m_lobbyCreationInfo.isCustom = true;
	m_lobbyCreationInfo.isPrivate = false;
	m_lobbyCreationInfo.gamemode = GameModeType::FreeForAll;

	float2 screenSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);
	float headerHeight = 50.f;
	// Server List Section
	{
		float padding = 20;
		float2 sectionPos(screenSize.x / 2, screenSize.y / 2);
		float2 sectionSize(310 + 220 + 150 + 170 + 200, 450);
		m_serverListSectionPosition = sectionPos;
		m_serverListSectionSize = sectionSize;
		{ // Main Section
			float2 pos = sectionPos;
			m_serverListSection = std::make_shared<WindowPanel>(GridPosition(float2(), sectionSize), L"", headerHeight);
			m_serverListSection->setTranslation(pos);
		}
		{ // title
			m_title = std::make_shared<Text>(GridPosition(float2(), float2(1000.0f, 60.f), HorAlign::Center, VerAlign::Bottom), mainTitleTextFormat, L"Lobby list");
			m_title->setTranslation(0, -sectionSize.y / 2 - headerHeight - 25);
			m_serverListSection->addChild(m_title);
		}
		{ // Column Headers
			std::shared_ptr<UIGroup> headerSection = std::make_shared<UIGroup>();
			m_serverListSection->addChild(headerSection);
			headerSection->setTranslation(0, -sectionSize.y / 2 - headerHeight / 2);
			float2 columnPosOffset = float2(-sectionSize.x / 2, 0);
			{ // Lobby Name
				float2 columnSize(310, headerHeight);
				float2 columnPos = columnPosOffset;
				columnPosOffset.x += columnSize.x;

				float2 pos = columnPos + float2(padding, 0);
				float2 size = columnSize - float2(padding, 0);
				std::shared_ptr<Text> shape = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), m_generalTextFormat, L"Name");
				headerSection->addChild(shape);
			}
			{ // Player count
				float2 columnSize(220, headerHeight);
				float2 columnPos = columnPosOffset;
				columnPosOffset.x += columnSize.x;

				float2 pos = columnPos + float2(padding, 0);
				float2 size = columnSize - float2(padding, 0);
				std::shared_ptr<Text> shape = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), m_generalTextFormat, L"Players");
				headerSection->addChild(shape);
			}
			{ // Lobby Status (Open, Full, InMatch)
				float2 columnSize(150, headerHeight);
				float2 columnPos = columnPosOffset;
				columnPosOffset.x += columnSize.x;

				float2 pos = columnPos + float2(padding, 0);
				float2 size = columnSize - float2(padding, 0);
				std::shared_ptr<Text> shape = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), m_generalTextFormat, L"Status");
				headerSection->addChild(shape);
			}
			{ // Settings state? (Default, Custom)
				float2 columnSize(170, headerHeight);
				float2 columnPos = columnPosOffset;
				columnPosOffset.x += columnSize.x;

				float2 pos = columnPos + float2(padding, 0);
				float2 size = columnSize - float2(padding, 0);
				std::shared_ptr<Text> shape = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), m_generalTextFormat, L"Settings");
				headerSection->addChild(shape);
			}
			{ // GameMode (free for all, teams)
				float2 columnSize(200, headerHeight);
				float2 columnPos = columnPosOffset;
				columnPosOffset.x += columnSize.x;

				float2 pos = columnPos + float2(padding, 0);
				float2 size = columnSize - float2(padding, 0);
				std::shared_ptr<Text> shape = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), m_generalTextFormat, L"Game Mode");
				headerSection->addChild(shape);
			}
		}
		{ // lobby list item container
			m_serverList_scrollableList = std::make_shared<ScrollableList>();
			m_serverList_scrollableList->setGridPosition(GridPosition(
				float2(),
				float2(sectionSize.x, sectionSize.y),
				HorAlign::Center, VerAlign::Top));
			m_serverList_scrollableList->setTranslation(0, -sectionSize.y / 2);
			m_serverList_scrollableList->setItemPadding(15);
			m_serverList_scrollableList->setEdgePadding(0, 0, 15, 15);
			m_serverListSection->addChild(m_serverList_scrollableList);
		}
		{ // Join Button
			float2 pos = float2(-sectionSize.x / 2 + +100, sectionSize.y / 2 + 50);
			float2 size(150, 50);
			m_serverList_joinButton = std::make_shared<Button>(GridPosition(float2(), size), m_buttonTextFormat, L"Join");
			m_serverListSection->addChild(m_serverList_joinButton);
			m_serverList_joinButton->setTranslation(pos);
			m_serverList_joinButton->setButtonColor(UIPalette::Purple, UIPalette::Purple, UIPalette::Purple);
			m_serverList_joinButton->setButtonOutlineColor(UIPalette::Transparent, UIPalette::White, UIPalette::CarrotOrange);
			m_serverList_joinButton->setButtonOutlineThickness(2.5f);
			m_serverList_joinButtonSymbol = std::make_shared<SVGLoader>(GridPosition(pos - float2(110, 0), size * 0.9f), L"Xbox_A.svg");
			m_serverListSection->addChild(m_serverList_joinButtonSymbol);
		}
	}
	// Lobby Creation
	{
		float2 sectionSize(300, m_serverListSectionSize.y);
		float2 sectionPos = m_serverListSectionPosition - m_serverListSectionSize / 2 + float2(-sectionSize.x - 20, 0);
		{ // Main Section
			m_lobbyCreationSection = std::make_shared<WindowPanel>(GridPosition(float2(), sectionSize, HorAlign::Left, VerAlign::Top), L"Lobby Creation", headerHeight);
			m_lobbyCreationSection->setTranslation(sectionPos);
		}
		{ // create button
			float2 pos(0, 0);
			float2 size(150, 50);
			std::shared_ptr<Button> button = std::make_shared<Button>(GridPosition(pos, size, HorAlign::Center, VerAlign::Center), m_buttonTextFormat, L"Create");
			button->setTranslation(sectionSize.x / 2, sectionSize.y + 50);
			button->setButtonColor(UIPalette::Purple, UIPalette::Purple, UIPalette::Purple);
			button->setButtonOutlineColor(UIPalette::Transparent, UIPalette::White, UIPalette::CarrotOrange);
			button->setButtonOutlineThickness(2.5f);
			m_lobbyCreationSection->addChild(button);
			m_lobbyCreation_createButton = button;
			m_lobbyCreation_createButtonSymbol = std::make_shared<SVGLoader>(GridPosition(pos, size * 0.9f), L"Xbox_X.svg");
			m_lobbyCreation_createButtonSymbol->setTranslation(sectionSize.x / 2 - 110, sectionSize.y + 50);
			m_lobbyCreationSection->addChild(m_lobbyCreation_createButtonSymbol);
		}
		{ // Body Section
			std::shared_ptr<UIGroup> bodySection = std::make_shared<UIGroup>();
			bodySection->setTranslation(0, 0);
			m_lobbyCreationSection->addChild(bodySection);
			/*
			* Allow spectators setting? (not needed as they may create a private lobby)
			*/
			float itemPadding = 20;
			float itemOffset = 10;
			{ // Name
				float2 pos(0, 0);
				float2 size(sectionSize.x - 10 * 2, 50);
				m_lobbyCreation_name = std::make_shared<Input>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top), L"Lobby Name");
				m_lobbyCreation_name->setTranslation(10, itemOffset);
				m_lobbyCreation_name->setInputLimit(20);
				m_lobbyCreation_name->setInput(m_lobbyCreationInfo.name);
				bodySection->addChild(m_lobbyCreation_name);
				itemOffset += size.y;
			}
			itemOffset += itemPadding + 10;
			{ // player capacity (doesnt hurt to have it)
				float2 pos(150, 0);
				float2 size(150 - 10 - 10, 30);
				m_lobbyCreation_playerCapacity = std::make_shared<IntegerStepper>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top), descriptiveTextFormat, L"Players", (int)m_lobbyCreationInfo.playerCapacity, 1, MAX_PLAYER_COUNT, 150.f);
				m_lobbyCreation_playerCapacity->setTranslation(10, itemOffset);
				bodySection->addChild(m_lobbyCreation_playerCapacity);
				itemOffset += size.y;
			}
			itemOffset += itemPadding;
			{ // visibility (public, private) ? (Checkbox)
				float2 pos(150, 0);
				float2 size(25, 25);
				m_lobbyCreation_visibility = std::make_shared<Checkbox>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top), descriptiveTextFormat, L"Private", 150.f);
				m_lobbyCreation_visibility->setTranslation(10, itemOffset);
				m_lobbyCreation_visibility->setCheckedStatus(m_lobbyCreationInfo.isPrivate);
				bodySection->addChild(m_lobbyCreation_visibility);
				itemOffset += size.y;
			}
			itemOffset += itemPadding;
			{ // Settings (Default, Custom) (Checkbox)
				float2 pos(150, 0);
				float2 size(25, 25);
				m_lobbyCreation_customSettings = std::make_shared<Checkbox>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top), descriptiveTextFormat, L"Custom", 150.f);
				m_lobbyCreation_customSettings->setTranslation(10, itemOffset);
				m_lobbyCreation_customSettings->setCheckedStatus(m_lobbyCreationInfo.isCustom);
				bodySection->addChild(m_lobbyCreation_customSettings);
				itemOffset += size.y;
			}
			itemOffset += itemPadding;
			{ // Game Mode (Free for all, Teams) (Dropdown)
				float2 pos(150, 0);
				float2 size(150 - 10 - 10, 40);
				m_lobbyCreation_gamemode = std::make_shared<DropDownSelection>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top), descriptiveTextFormat, smallDescriptiveTextFormat, L"Game Mode", GAMEMODE_TYPE_STRING[1], 150.f);
				m_lobbyCreation_gamemode->setTranslation(10, itemOffset);
				for (size_t i = 2; i < ARRAYSIZE(GAMEMODE_TYPE_STRING); i++)
					m_lobbyCreation_gamemode->addDropDownOption(GAMEMODE_TYPE_STRING[i], smallDescriptiveTextFormat);
				m_lobbyCreation_gamemode->setSelectedOption(GAMEMODE_TYPE_STRING[(uint8_t)m_lobbyCreationInfo.gamemode]);
				bodySection->addChild(m_lobbyCreation_gamemode);
				itemOffset += size.y;
			}
		}
	}

	// Lobby Filter
	{
		float2 sectionSize(300, m_serverListSectionSize.y);
		float2 sectionPos = m_serverListSectionPosition + float2(m_serverListSectionSize.x / 2, -m_serverListSectionSize.y / 2) + float2(20, 0);
		{ // Main Section
			m_lobbyFilterSection = std::make_shared<WindowPanel>(GridPosition(float2(), sectionSize, HorAlign::Left, VerAlign::Top), L"Lobby Filtering", headerHeight);
			m_lobbyFilterSection->setTranslation(sectionPos);
		}
		{ // Body Section
			std::shared_ptr<UIGroup> bodySection = std::make_shared<UIGroup>();
			bodySection->setTranslation(0, 0);
			m_lobbyFilterSection->addChild(bodySection);
			/*
			* Note: only shows public lobbies
			 */
			float itemPadding = 20;
			float itemOffset = 10;
			{ // Search Name
				float2 size(sectionSize.x - 20, 50);
				m_lobbyFilter_nameSearch = std::make_shared<Input>(GridPosition(float2(), size, HorAlign::Left, VerAlign::Top), L"Search Name");
				m_lobbyFilter_nameSearch->setTranslation(10, itemOffset);
				bodySection->addChild(m_lobbyFilter_nameSearch);
				itemOffset += size.y + itemPadding + 20;
			}
			{ // Filter Settings (Default, Custom)
				float2 pos(200.f, 0);
				float2 size(25, 25);
				m_lobbyFilter_showCustom = std::make_shared<Checkbox>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top), descriptiveTextFormat, L"Show Custom", 200.f);
				m_lobbyFilter_showCustom->setTranslation(10, itemOffset);
				m_lobbyFilter_showCustom->setCheckedStatus(m_lobbyFilterSettings.showCustom);
				bodySection->addChild(m_lobbyFilter_showCustom);
				itemOffset += size.y + itemPadding;
			}
			{ // show only open lobbies (not ongoing and not full)
				float2 pos(200.f, 0);
				float2 size(25, 25);
				m_lobbyFilter_showOpen = std::make_shared<Checkbox>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top), descriptiveTextFormat, L"Show Open", 200.f);
				m_lobbyFilter_showOpen->setTranslation(10, itemOffset);
				m_lobbyFilter_showOpen->setCheckedStatus(m_lobbyFilterSettings.showOpen);
				bodySection->addChild(m_lobbyFilter_showOpen);
				itemOffset += size.y + itemPadding;
			}
			{ // Filter Game Mode (Free for all, Teams)
				float2 pos(150.f, 0);
				float2 size(sectionSize.x - 20 - 150.f, 40);
				m_lobbyFilter_gamemodes = std::make_shared<DropDownSelection>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top), descriptiveTextFormat, smallDescriptiveTextFormat, L"Game Modes", GAMEMODE_FILTER_STRING[0], 150.f);
				m_lobbyFilter_gamemodes->setTranslation(10, itemOffset);
				for (size_t i = 1; i < ARRAYSIZE(GAMEMODE_FILTER_STRING); i++)
					m_lobbyFilter_gamemodes->addDropDownOption(GAMEMODE_FILTER_STRING[i], smallDescriptiveTextFormat);
				m_lobbyFilter_gamemodes->setSelectedOption(GAMEMODE_FILTER_STRING[(uint8_t)m_lobbyFilterSettings.gamemode]);
				bodySection->addChild(m_lobbyFilter_gamemodes);
				itemOffset += size.y + itemPadding;
			}
		}
	}
	{ // Group Manager
		float2 size(450, 20.f * 2 + MAX_PLAYERS_LOBBY * 25.f + (MAX_PLAYERS_LOBBY - 1) * 20.f);
		m_groupManager = std::make_shared<PlayerGroupWidget>(GridPosition(float2(), size, HorAlign::Right, VerAlign::Bottom));
		m_groupManager->setTranslation(screenSize.x - 300, screenSize.y - 50.f);
	}
}

void LobbyListUIState::init()
{

}

void LobbyListUIState::update(double dt)
{
	CommonMenuFoundation::update(dt);
	if (Client::getInstance()->m_gameState != ClientGameState::lobbyList)
	{
		if (Client::getInstance()->m_gameState == ClientGameState::lobby)
		{
			push<LobbyUIState>();
		}
		else if (Client::getInstance()->m_gameState == ClientGameState::disconnected || Client::getInstance()->m_gameState == ClientGameState::offline)
		{
			pop_multi<StartUIState>(false);
		}
	}

	if (GP::getInstance()->gamePadPressed(GamePadButton::B))
		m_backButton->setGamepadDown(true);
	if (m_backButton->checkMouseClick() || GP::getInstance()->gamePadReleased(GamePadButton::B))
	{
		m_backButton->setGamepadDown(false);
		pop_one(false);
	}

	// update server list
	{
		const std::vector<NetShared::LobbyInfo>& lobbyInfo = Client::getInstance()->m_lobbies;
		// check if lobbyInfo has changed
		bool lobbiesChanged = false;
		if (lobbyInfo.size() == m_preLobbies.size()) {
			for (size_t i = 0; i < lobbyInfo.size(); i++)
			{
				if (!(lobbyInfo[i] == m_preLobbies[i])) {
					lobbiesChanged = true;
					break;
				}
			}
		}
		else {
			lobbiesChanged = true;
		}
		// update local lobby info if changed
		if (lobbiesChanged)
			m_preLobbies = lobbyInfo;

		// update lobby list items
		if (lobbiesChanged || m_lobbyFilterSettingsUpdated) {
			m_lobbyFilterSettingsUpdated = false;
			updateLobbyListItems();
		}

		// update join button
		int lobbySelection = m_serverList_scrollableList->getSelectedIndex();
		bool joinVisibility = (lobbySelection != -1 && m_lobbyListItems[lobbySelection]->getlobbyInfo().inLobby);
		m_serverList_joinButton->setVisibility(joinVisibility);
		m_serverList_joinButtonSymbol->setVisibility(joinVisibility && Controls::usingGamePad());
		if (GP::getInstance()->gamePadPressed(GamePadButton::A))
			m_serverList_joinButton->setGamepadDown(true);
		if (m_serverList_joinButton->checkMouseClick() || GP::getInstance()->gamePadReleased(GamePadButton::A)) {
			m_serverList_joinButton->setGamepadDown(false);
			if (joinVisibility) {
				NetShared::LobbyInfo lobby = m_lobbyListItems[lobbySelection]->getlobbyInfo();
				if (lobby.inLobby)
					Client::getInstance()->joinLobby(lobby.lobbyId);
				else
					Client::getInstance()->spectateLobby(lobby.lobbyId);
			}
		}

		if (Controls::usingGamePad() && m_serverList_scrollableList->getSelectedIndex() < 0)
			m_serverList_scrollableList->setSelectedIndex(0);

		m_serverList_scrollableList->updateInteraction();
		if (GP::getInstance()->gamePadPressed(GamePadButton::D_UP))
			m_serverList_scrollableList->setSelectedIndex(m_serverList_scrollableList->getSelectedIndex() - 1);
		if (GP::getInstance()->gamePadPressed(GamePadButton::D_DOWN))
			m_serverList_scrollableList->setSelectedIndex(m_serverList_scrollableList->getSelectedIndex() + 1);
	}

	// update Lobby Creation
	{
		// name
		if (m_lobbyCreation_name->checkInput((float)dt)) {
			m_lobbyCreationInfo.name = m_lobbyCreation_name->getInput();
		}

		// player capacity
		m_lobbyCreation_playerCapacity->updateInteraction();
		m_lobbyCreationInfo.playerCapacity = m_lobbyCreation_playerCapacity->getValue();

		// visibility checkbox
		if (m_lobbyCreation_visibility->checkIfMouseChecked()) {
			m_lobbyCreationInfo.isPrivate = true;
		}
		else if (m_lobbyCreation_visibility->checkIfMouseUnchecked()) {
			m_lobbyCreationInfo.isPrivate = false;
		}

		// custom setting checkbox
		if (m_lobbyCreation_customSettings->checkIfMouseChecked()) {
			m_lobbyCreationInfo.isCustom = true;
		}
		else if (m_lobbyCreation_customSettings->checkIfMouseUnchecked()) {
			m_lobbyCreationInfo.isCustom = false;
		}

		// gamemode dropdown
		if (m_lobbyCreation_gamemode->checkMouseClick()) {
			GameModeType gamemode = GameModeType::None;
			std::wstring str = m_lobbyCreation_gamemode->getSelectedTextOption();
			for (size_t i = 0; i < ARRAYSIZE(GAMEMODE_TYPE_STRING); i++)
			{
				if (GAMEMODE_TYPE_STRING[i] == str) {
					gamemode = (GameModeType)i;
					break;
				}
			}
			m_lobbyCreationInfo.gamemode = gamemode;
		}

		// create button
		bool mayCreateLobby = (m_lobbyCreationInfo.name.length() > 0);
		m_lobbyCreation_createButton->setVisibility(mayCreateLobby);
		m_lobbyCreation_createButtonSymbol->setVisibility(mayCreateLobby && Controls::usingGamePad());
		if (GP::getInstance()->gamePadPressed(GamePadButton::X))
			m_lobbyCreation_createButton->setGamepadDown(true);
		if (m_lobbyCreation_createButton->checkMouseClick() || GP::getInstance()->gamePadReleased(GamePadButton::X)) {
			m_lobbyCreation_createButton->setGamepadDown(false);
			if (mayCreateLobby)
				Client::getInstance()->createLobby(m_lobbyCreationInfo);
		}
	}

	// update lobby filtering
	{
		// name search
		if (m_lobbyFilter_nameSearch->checkInput((float)dt)) {
			m_lobbyFilterSettings.nameSearch = m_lobbyFilter_nameSearch->getInput();
			m_lobbyFilterSettingsUpdated = true;
		}

		// show custom
		if (m_lobbyFilter_showCustom->checkIfMouseChecked()) {
			m_lobbyFilterSettings.showCustom = true;
			m_lobbyFilterSettingsUpdated = true;
		}
		else if (m_lobbyFilter_showCustom->checkIfMouseUnchecked()) {
			m_lobbyFilterSettings.showCustom = false;
			m_lobbyFilterSettingsUpdated = true;
		}

		// show open
		if (m_lobbyFilter_showOpen->checkIfMouseChecked()) {
			m_lobbyFilterSettings.showOpen = true;
			m_lobbyFilterSettingsUpdated = true;
		}
		else if (m_lobbyFilter_showOpen->checkIfMouseUnchecked()) {
			m_lobbyFilterSettings.showOpen = false;
			m_lobbyFilterSettingsUpdated = true;
		}

		// gamemodes
		if (m_lobbyFilter_gamemodes->checkMouseClick()) {
			GameModeType gamemode = GameModeType::None;
			std::wstring str = m_lobbyFilter_gamemodes->getSelectedTextOption();
			for (size_t i = 0; i < ARRAYSIZE(GAMEMODE_FILTER_STRING); i++)
			{
				if (GAMEMODE_FILTER_STRING[i] == str) {
					gamemode = (GameModeType)i;
					break;
				}
			}
			m_lobbyFilterSettings.gamemode = gamemode;
			m_lobbyFilterSettingsUpdated = true;
		}
	}

	m_groupManager->updateInteraction(dt);
}

void LobbyListUIState::draw()
{
}

void LobbyListUIState::drawUI()
{
	Graphics2D::BeginDraw();

	std::vector<NetShared::LobbyInfo>* lobbyInfo = &Client::getInstance()->m_lobbies;

	CommonMenuFoundation::drawUI_background();
	m_title->render();
	m_backButton->render();

	m_serverListSection->render();

	m_lobbyCreationSection->render();

	m_lobbyFilterSection->render();

	m_groupManager->render();

	CommonMenuFoundation::drawUI_cursor();

	Graphics2D::EndDraw();
}

void LobbyListUIState::play()
{
	IO::get()->setMouseModeAbsolute();
	Client::getInstance()->m_networkActive = true;
}

void LobbyListUIState::pause()
{
}

void LobbyListUIState::restart()
{
}
