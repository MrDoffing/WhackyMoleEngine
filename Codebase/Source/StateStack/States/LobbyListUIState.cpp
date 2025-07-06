#include "pch.h"
#include "LobbyListUIState.h"
#include "Network.h"
#include "States.h"
#include "GamePadHandler.h"
#include "Localization.h"
#include <algorithm> // transform wstring to lowercase

// Static game mode strings
static std::wstring GAMEMODE_TYPE_STRING[(uint8_t)GameModeType::LENGTH];
static std::wstring GAMEMODE_FILTER_STRING[(uint8_t)GameModeType::LENGTH];

// Initialize the game mode strings
static void InitializeGameModeStrings() {
	GAMEMODE_TYPE_STRING[0] = Localization::getWString(L"ui.lobby.none");
	GAMEMODE_TYPE_STRING[1] = Localization::getWString(L"ui.lobby.ffa_4p");
	GAMEMODE_TYPE_STRING[2] = Localization::getWString(L"ui.lobby.ffa_8p");
	GAMEMODE_TYPE_STRING[3] = Localization::getWString(L"ui.lobby.teams_4v4");
	GAMEMODE_TYPE_STRING[4] = Localization::getWString(L"ui.lobby.teams_2v2v2v2");

	GAMEMODE_FILTER_STRING[0] = Localization::getWString(L"ui.lobby.all");
	GAMEMODE_FILTER_STRING[1] = Localization::getWString(L"ui.lobby.ffa_4p");
	GAMEMODE_FILTER_STRING[2] = Localization::getWString(L"ui.lobby.ffa_8p");
	GAMEMODE_FILTER_STRING[3] = Localization::getWString(L"ui.lobby.teams_4v4");
	GAMEMODE_FILTER_STRING[4] = Localization::getWString(L"ui.lobby.teams_2v2v2v2");
}

struct LobbyListItemInfo
{
	std::wstring name;
	bool inLobby = true;
	CLobbyID lobbyId = k_steamIDNil;
	int nrOfPlayers = 0;
	int nrOfMaxPlayers = 0;
	//int nrOfSpectators = 0;
	bool lockedSettings = false;
	GameModeType gamemode = GameModeType::None;
};
LobbyListItemInfo createLobbyInfo(const LobbyInfo& lobbyInfo)
{
	LobbyListItemInfo out;
	out.lobbyId = lobbyInfo.gameServer;
	out.nrOfMaxPlayers = lobbyInfo.playerCapacity;
	out.nrOfPlayers = lobbyInfo.playerCount;
	out.name = str2wstr(lobbyInfo.dataDictionary.getValueFromKey("name"));
	out.inLobby = !lobbyInfo.dataDictionary.getValueFromKey_asBool("inMatch");
	out.gamemode = (GameModeType)lobbyInfo.dataDictionary.getValueFromKey_asInt("gamemode", (int)GameModeType::FFA8P);
	bool isCustom = lobbyInfo.dataDictionary.getValueFromKey_asBool("isCustom", true);
	out.lockedSettings = !isCustom; // unlocked if custom
	return out;
}

class LobbyListItem : public UIComponent
{
private:
	LobbyListItemInfo m_lobbyInfo;
	std::shared_ptr<UIGroup> m_group;
	std::shared_ptr<Text> m_text_name;
	std::shared_ptr<Text> m_text_players;
	std::shared_ptr<Text> m_text_status;
	std::shared_ptr<Text> m_text_settings;
	std::shared_ptr<Text> m_text_gamemode;

	bool m_isSelected = false;

private:
	void scale() override {}
	void update() override {}
	void draw(const D2D1::Matrix3x2F& transform) override {}
public:

	void set(const LobbyListItemInfo& lobbyInfo) {
		m_lobbyInfo = lobbyInfo;

		std::wstring wname = std::wstring(lobbyInfo.name.begin(), lobbyInfo.name.end());
		m_text_name->setText(wname);
		std::wstring wstr_players;
		wstr_players += std::to_wstring(lobbyInfo.nrOfPlayers) + L" / " + std::to_wstring(lobbyInfo.nrOfMaxPlayers);
		//if (lobbyInfo.nrOfSpectators > 0)
		//	wstr_players += L" (" + std::to_wstring(lobbyInfo.nrOfSpectators) + L" Queued)";
		m_text_players->setText(wstr_players);
		std::wstring wstr_status;
		if (!lobbyInfo.inLobby)
			wstr_status = Localization::getWString(L"ui.lobby.in_match");
		else if (lobbyInfo.nrOfPlayers == lobbyInfo.nrOfMaxPlayers)
			wstr_status = Localization::getWString(L"ui.lobby.full");
		else
			wstr_status = Localization::getWString(L"ui.lobby.open");
		m_text_status->setText(wstr_status);
		m_text_settings->setText(lobbyInfo.lockedSettings ? Localization::getWString(L"ui.lobby.default") : Localization::getWString(L"ui.lobby.custom"));
		std::wstring wstr_gamemode = Localization::getWString(L"ui.lobby.none");
		switch (lobbyInfo.gamemode)
		{
		case GameModeType::FFA4P:
			wstr_gamemode = Localization::getWString(L"ui.lobby.ffa_4p");
			break;
		case GameModeType::FFA8P:
			wstr_gamemode = Localization::getWString(L"ui.lobby.ffa_8p");
			break;
		case GameModeType::Teams2:
			wstr_gamemode = Localization::getWString(L"ui.lobby.teams_4v4");
			break;
		case GameModeType::Teams4:
			wstr_gamemode = Localization::getWString(L"ui.lobby.teams_2v2v2v2");
			break;
		}
		m_text_gamemode->setText(wstr_gamemode);
	}
	const LobbyListItemInfo& getLobbyInfo() const {
		return m_lobbyInfo;
	}

	LobbyListItem() {
		std::shared_ptr<TextFormat> generalTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 25.0f);
		generalTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
		generalTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

		float padding = 20;
		float columnOffset = 0;
		float columnHeight = 25;
		{ // name
			float columnWidth = 310;
			float2 pos(columnOffset + padding, 0);
			float2 size(columnWidth - padding, columnHeight);
			m_text_name = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), generalTextFormat, Localization::getWString(L"ui.lobby.name"));
			columnOffset += columnWidth;
		}
		{ // players
			float columnWidth = 220;
			float2 pos(columnOffset + padding, 0);
			float2 size(columnWidth - padding, columnHeight);
			m_text_players = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), generalTextFormat, Localization::getWString(L"ui.lobby.players"));
			columnOffset += columnWidth;
		}
		{ // status
			float columnWidth = 150;
			float2 pos(columnOffset + padding, 0);
			float2 size(columnWidth - padding, columnHeight);
			m_text_status = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), generalTextFormat, Localization::getWString(L"ui.lobby.status"));
			columnOffset += columnWidth;
		}
		{ // settings
			float columnWidth = 170;
			float2 pos(columnOffset + padding, 0);
			float2 size(columnWidth - padding, columnHeight);
			m_text_settings = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), generalTextFormat, Localization::getWString(L"ui.lobby.settings"));
			columnOffset += columnWidth;
		}
		{ // settings
			float columnWidth = 200;
			float2 pos(columnOffset + padding, 0);
			float2 size(columnWidth - padding, columnHeight);
			m_text_gamemode = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), generalTextFormat, Localization::getWString(L"ui.lobby.game_mode"));
			columnOffset += columnWidth;
		}

		setGridPosition(GridPosition(float2(), float2(columnOffset, columnHeight), HorAlign::Left, VerAlign::Top));
		m_group = std::make_shared<UIGroup>();
		m_group->setTranslation(0, columnHeight / 2); // vertical center

		UINode::addChild(m_group);
		m_group->addChild(m_text_name);
		m_group->addChild(m_text_players);
		m_group->addChild(m_text_status);
		m_group->addChild(m_text_settings);
		m_group->addChild(m_text_gamemode);
	}
};

//class PlayerGroupWidget : public UIComponent {
//private:
//	bool m_inGroup = false;
//	NetShared::GroupInfo m_groupInfo;
//
//	std::shared_ptr<UIGroup> m_group;
//	// background stuff
//	std::shared_ptr<UIRectangle> m_footerBackground;
//	std::shared_ptr<UIRectangle> m_headerBackground;
//	std::shared_ptr<UIRectangle> m_bodyBackground;
//	std::shared_ptr<Text> m_headerText;
//	std::shared_ptr<Text> m_headerText_status;
//	std::shared_ptr<Button> m_closeButton;
//	std::shared_ptr<UIClipRegion> m_clipRegion;
//
//	// open/close interaction
//	bool m_open = false;
//	float m_closeTimer = 1.f;
//	const float CLOSING_DURATION = 0.3f;
//
//	// in group
//	std::shared_ptr<UIGroup> m_inGroupSection;
//	std::shared_ptr<UIGroup> m_footerSection;
//	std::shared_ptr<Button> m_leaveGroupButton;
//	std::shared_ptr<Button> m_followGroupButton;
//	std::shared_ptr<Text> m_memberNameTexts[MAX_PLAYERS_LOBBY];
//
//	// no group
//	std::shared_ptr<UIGroup> m_noGroupSection;
//	std::shared_ptr<Button> m_createGroupButton;
//	std::shared_ptr<Button> m_joinGroupButton;
//	std::shared_ptr<Text> m_groupInputText;
//	std::shared_ptr<DigitInput> m_groupInput;
//
//private:
//	void draw(const D2D1::Matrix3x2F& transform) override {
//
//	}
//	void onRectChange(const D2D1_RECT_F& rect) override {
//		D2D1_RECT_F headerRect = D2D1::RectF(rect.left, rect.top - 50.f, rect.right, rect.top);
//		D2D1_RECT_F bodyRect = D2D1::RectF(rect.left, rect.top - 50.f, rect.right, rect.bottom + 50.f);
//		m_bodyBackground->setGridPosition(bodyRect);
//		m_headerBackground->setGridPosition(headerRect);
//		m_headerText->setGridPosition(headerRect);
//		m_headerText_status->setGridPosition(headerRect);
//		m_clipRegion->setGridPosition(rect);
//		m_closeButton->setTranslation(headerRect.right - 25.f / 2 - 25.f, (headerRect.top + headerRect.bottom) / 2);
//
//		D2D1_RECT_F footerRect = D2D1::RectF(rect.left, rect.bottom, rect.right, rect.bottom + 50.f);
//		m_footerBackground->setGridPosition(footerRect);
//		m_footerBackground->getFillBrush().setLinearGradientPoints(float2(0, footerRect.top), float2(0, footerRect.bottom));
//		//m_leaveGroupButton->setTranslation(rect.right - rect.left, rect.bottom - rect.top);
//		m_leaveGroupButton->setTranslation(footerRect.right, footerRect.top);
//		m_followGroupButton->setTranslation(footerRect.left, footerRect.top);
//
//		m_noGroupSection->setTranslation((rect.right + rect.left) / 2, rect.top); // center, top
//		m_inGroupSection->setTranslation(rect.left, rect.top); // left, top
//		m_headerBackground->getFillBrush().setLinearGradientPoints(float2(0, headerRect.top), float2(0, headerRect.bottom));
//	}
//
//	void setGroupInfo(bool inGroup, const NetShared::GroupInfo& groupInfo) {
//		if (inGroup) {
//			{ // header
//				std::wstring wstrGroupId = std::to_wstring(m_groupInfo.id);
//				int digitCount = 4;
//				int remainingZeros = digitCount - Clamp((int)wstrGroupId.length(), 0, digitCount);
//				for (size_t i = 0; i < remainingZeros; i++)
//					wstrGroupId.insert(wstrGroupId.begin(), L'0');
//				std::wstring headerText = L"Group " + wstrGroupId + L" (" + std::to_wstring(m_groupInfo.nrOfMembers) + L"/" + std::to_wstring(ARRAYSIZE(m_groupInfo.members)) + L")";
//				m_headerText->setText(headerText);
//			}
//			{ // status
//				std::wstring gameStatusStr[(uint8_t)NetShared::GroupStatus::LENGTH] = {
//					L"Browsing",
//					L"Searching",
//					L"In Lobby",
//					L"In Game"
//				};
//				std::wstring statusStr = L"(" + gameStatusStr[(uint8_t)groupInfo.status] + L")";
//				m_headerText_status->setText(statusStr);
//			}
//			{ // Players
//				for (size_t i = 0; i < MAX_PLAYERS_LOBBY; i++)
//				{
//					bool isMember = (i < m_groupInfo.nrOfMembers);
//					bool localPlayer = (m_groupInfo.members[i].clientId == Network::getInstance()->getClientId());
//					m_memberNameTexts[i]->setText(isMember ? m_groupInfo.members[i].name : L"------");
//					m_memberNameTexts[i]->setColor(localPlayer ? UIPalette::CarrotOrange : UIPalette::White);
//				}
//			}
//		}
//		else {
//			m_headerText->setText(L"Group");
//			m_headerText_status->setText(L"");
//		}
//	}
//
//public:
//	void updateInteraction(double dt) {
//		if (m_inGroup != Network::getInstance()->m_inGroup) {
//			m_inGroup = Network::getInstance()->m_inGroup;
//			m_noGroupSection->setVisibility(!m_inGroup);
//			m_inGroupSection->setVisibility(m_inGroup);
//			m_footerSection->setVisibility(m_inGroup);
//		}
//		if (m_inGroup) {
//			m_groupInfo = Network::getInstance()->m_groupInfo;
//		}
//		setGroupInfo(m_inGroup, m_groupInfo);
//
//		// Check open/close mouse trigger behaviour
//		if (m_open) {
//			if (!m_bodyBackground->checkMouseIntersection()) {
//				m_open = false; // close
//			}
//		}
//		else {
//			if (m_headerBackground->checkMouseIntersection() || m_footerBackground->checkMouseIntersection()) {
//				m_open = true; // open
//			}
//		}
//
//		//if (m_closeButton->checkMouseClick()) {
//		//	m_open = !m_open;
//		//}
//		m_closeTimer = Clamp<float>(m_closeTimer + (float)dt * (m_open ? -1.f : 1.f), 0.f, CLOSING_DURATION);
//		D2D1_RECT_F rect = getLocalRect();
//		float rectHeight = rect.bottom - rect.top;
//		float closeAnimFactor = m_closeTimer / CLOSING_DURATION;
//		m_group->setTranslation(0, rectHeight * closeAnimFactor);
//
//		if (m_inGroup) {
//			// in group
//			if (m_leaveGroupButton->checkMouseClick()) {
//				Network::getInstance()->leaveGroup();
//			}
//			if (m_followGroupButton->checkMouseClick()) {
//				Network::getInstance()->followGroup();
//			}
//		}
//		else {
//			// no group
//			if (m_open) {
//				m_groupInput->updateInteraction(dt);
//				if (m_createGroupButton->checkMouseClick()) {
//					Network::getInstance()->createGroup();
//				}
//				if (m_joinGroupButton->checkMouseClick()) {
//					Network::getInstance()->joinGroup((GroupID)m_groupInput->getInput());
//				}
//			}
//		}
//	}
//
//	PlayerGroupWidget(GridPosition position) {
//		std::shared_ptr<TextFormat> headerTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 25.0f);
//		headerTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
//		headerTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
//
//		std::shared_ptr<TextFormat> headerTextFormat_rightAligned = std::make_shared<TextFormat>(UIFonts::GameUI::General, 25.0f);
//		headerTextFormat_rightAligned->setTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
//		headerTextFormat_rightAligned->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
//
//
//		std::shared_ptr<TextFormat> descriptiveTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 25.0f);
//		descriptiveTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
//		descriptiveTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
//
//		std::shared_ptr<TextFormat> buttonTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);
//		buttonTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
//		buttonTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
//
//		m_bodyBackground = std::make_shared<UIRectangle>();
//		m_bodyBackground->getFillBrush().setSolidColor(UIPalette::GameUI::SectionBackground);
//		//m_bodyBackground->getFillBrush().setSolidColor(UIPalette::BlackPurple);
//		m_bodyBackground->setSolidOutline(0xffffff, 2.5);
//		m_bodyBackground->setRoundness(5.f);
//		m_headerBackground = std::make_shared<UIRectangle>();
//		m_headerBackground->setVerticalFillGradient(UIPalette::GameUI::SectionHeaderFadeBegin, UIPalette::GameUI::SectionHeaderFadeEnd);
//		m_headerBackground->setSolidOutline(0xffffff, 2.5);
//		m_headerBackground->setRoundness(5.f);
//		m_headerText = std::make_shared<Text>(GridPosition(), headerTextFormat, L"Group");
//		m_headerText->setTranslation(20, 0);
//		m_headerText_status = std::make_shared<Text>(GridPosition(), headerTextFormat_rightAligned, L"(Status)");
//		m_headerText_status->setTranslation(-20, 0);
//		m_headerText_status->setColor(Color(0x909090, 1.f));
//		m_closeButton = std::make_shared<Button>(GridPosition(float2(), float2(25, 25)), buttonTextFormat, L"V");
//		m_clipRegion = std::make_shared<UIClipRegion>();
//
//		m_footerBackground = std::make_shared<UIRectangle>(GridPosition());
//		m_footerBackground->setSolidOutline(UIPalette::White, 2.5f);
//		m_footerBackground->setVerticalFillGradient(UIPalette::Purple, UIPalette::DarkPurple);
//		m_footerBackground->setRoundness(5.f);
//
//		{ // no group section
//			float offset = 20;
//			m_noGroupSection = std::make_shared<UIGroup>();
//			{ // create button
//				float2 size(150, 50);
//				float2 pos(0, offset);
//				m_createGroupButton = std::make_shared<Button>(GridPosition(float2(), size, HorAlign::Center, VerAlign::Top), buttonTextFormat, L"Create");
//				m_createGroupButton->setTranslation(pos);
//				m_noGroupSection->addChild(m_createGroupButton);
//				offset += size.y + 10;
//			}
//			{ // join button
//				float2 size(150, 50);
//				float2 pos(0, offset);
//				m_joinGroupButton = std::make_shared<Button>(GridPosition(float2(), size, HorAlign::Center, VerAlign::Top), buttonTextFormat, L"Join");
//				m_joinGroupButton->setTranslation(pos);
//				m_noGroupSection->addChild(m_joinGroupButton);
//				offset += size.y + 10;
//			}
//			{ // outline background
//				float padding = 10.f;
//				offset += padding;
//				float2 size(300 - 20 * 2, 25 + 10 + 30 + padding * 2);
//				float2 pos(0, offset - padding);
//				std::shared_ptr<UIRectangle> outline = std::make_shared<UIRectangle>(GridPosition(float2(), size, HorAlign::Center, VerAlign::Top));
//				outline->setTranslation(pos);
//				m_noGroupSection->addChild(outline);
//				outline->getFillBrush().setSolidColor(UIPalette::Transparent);
//				outline->setSolidOutline(UIPalette::White, 2.5);
//				outline->setRoundness(5.f);
//			}
//			{ // input descriptor text
//				float2 size(100, 25);
//				float2 pos(0, offset);
//				m_groupInputText = std::make_shared<Text>(GridPosition(float2(), float2(100, 25), HorAlign::Center, VerAlign::Top), descriptiveTextFormat, L"Group ID");
//				m_groupInputText->setTranslation(pos);
//				m_noGroupSection->addChild(m_groupInputText);
//				offset += size.y + 10;
//			}
//			{ // group id input
//				float height = 30.f;
//				float2 pos(0, offset);
//				m_groupInput = std::make_shared<DigitInput>(4, height);
//				D2D1_RECT_F rect = m_groupInput->getLocalRect();
//				m_groupInput->setTranslation(pos + float2(-(rect.right - rect.left) / 2, 0));
//				m_noGroupSection->addChild(m_groupInput);
//				offset += height + 10;
//			}
//			m_noGroupSection->addChild(m_noGroupSection);
//		}
//		{ // in group
//			m_inGroupSection = std::make_shared<UIGroup>();
//			m_inGroupSection->setVisibility(false);
//			{ // players
//				for (size_t i = 0; i < ARRAYSIZE(m_memberNameTexts); i++)
//				{
//					m_memberNameTexts[i] = std::make_shared<Text>(GridPosition(float2(), float2(300, 25), HorAlign::Left, VerAlign::Top), headerTextFormat, L"");
//					m_memberNameTexts[i]->setTranslation(20, 20.f + (25.f + 20.f) * i);
//					m_inGroupSection->addChild(m_memberNameTexts[i]);
//				}
//			}
//			m_footerSection = std::make_shared<UIGroup>();
//			m_footerSection->setVisibility(false);
//			m_footerBackground->addChild(m_footerSection);
//			{ // leave button
//				float2 size(150, 30);
//				float2 pos(-20, 25);
//				m_leaveGroupButton = std::make_shared<Button>(GridPosition(pos, size, HorAlign::Right, VerAlign::Center), buttonTextFormat, L"Leave");
//				m_footerSection->addChild(m_leaveGroupButton);
//			}
//			{ // follow button
//				float2 size(150, 30);
//				float2 pos(20, 25);
//				m_followGroupButton = std::make_shared<Button>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), buttonTextFormat, L"Follow");
//				m_footerSection->addChild(m_followGroupButton);
//			}
//		}
//
//		setGridPosition(position);
//
//		m_group = std::make_shared<UIGroup>();
//		UINode::addChild(m_group);
//		UINode::addChild(m_footerBackground);
//		m_group->addChild(m_bodyBackground);
//		m_group->addChild(m_headerBackground);
//		m_group->addChild(m_headerText);
//		m_group->addChild(m_headerText_status);
//		//m_group->addChild(m_closeButton);
//		m_group->addChild(m_clipRegion);
//		m_clipRegion->addChild(m_noGroupSection);
//		m_clipRegion->addChild(m_inGroupSection);
//	}
//};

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
	const std::vector<LobbyInfo>& lobbiesInfo = m_lobbyListManager.getLobbies();

	// remember selected lobby id
	int selectedLobbyIndex = m_serverList_scrollableList->getSelectedIndex();
	CLobbyID selectedLobbyId = k_steamIDNil;
	if (selectedLobbyIndex != -1)
		selectedLobbyId = m_lobbyListItems[selectedLobbyIndex]->getLobbyInfo().lobbyId;

	m_lobbyListItems.clear();
	m_serverList_scrollableList->clearItems();
	m_lobbyListItems.reserve(lobbiesInfo.size());

	for (size_t i = 0; i < lobbiesInfo.size(); i++) {
		const LobbyListItemInfo lobbyInfo = createLobbyInfo(lobbiesInfo[i]);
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
	if (selectedLobbyId != k_steamIDNil) {
		for (size_t i = 0; i < m_lobbyListItems.size(); i++)
		{
			if (m_lobbyListItems[i]->getLobbyInfo().lobbyId == selectedLobbyId) {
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
	std::shared_ptr<TextFormat> mainTitleTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 60.0f);
	std::shared_ptr<TextFormat> descriptiveTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 25.0f);
	descriptiveTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	descriptiveTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	std::shared_ptr<TextFormat> smallDescriptiveTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 20.0f);
	smallDescriptiveTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	smallDescriptiveTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	m_buttonTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);
	m_generalTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);
	m_generalTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	m_generalTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	const float2 screenSize((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);

	m_backButton = std::make_shared<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), m_buttonTextFormat, Localization::getWString(L"ui.common.back"), 10.0f);

	// default settings
	std::string name = Network::getInstance()->getName();
	std::wstring lobbyName = L"";
	if (name.size() > 0)
		lobbyName = L"Lobby " + std::wstring(name.begin(), name.end());
	m_lobbyCreationInfo.name = lobbyName;
	m_lobbyCreationInfo.playerCapacity = MAX_PLAYER_COUNT;
	m_lobbyCreationInfo.isCustom = true;
	m_lobbyCreationInfo.isPrivate = false;
	m_lobbyCreationInfo.gamemode = GameModeType::FFA8P;

	m_mainSection = std::make_shared<UIGroup>();
	m_mainSection->setIsRootParent(true);
	m_mainSection->setTranslation(screenSize * 0.5f);

	float headerHeight = 50.f;
	// Server List Section
	{
		float padding = 20;
		float2 sectionPos(0, 0);
		float2 sectionSize(310 + 220 + 150 + 170 + 200, 450);
		m_serverListSectionPosition = sectionPos;
		m_serverListSectionSize = sectionSize;
		{ // Main Section
			float2 pos = sectionPos;
			m_serverListSection = std::make_shared<WindowPanel>(GridPosition(float2(), sectionSize), L"", headerHeight);
			m_serverListSection->setTranslation(pos);
			m_mainSection->addChild(m_serverListSection);
		}
		{ // title
			m_title = std::make_shared<Text>(GridPosition(float2(), float2(1000.0f, 60.f), HorAlign::Center, VerAlign::Bottom), mainTitleTextFormat, Localization::getWString(L"ui.lobby.list_title"));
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
				std::shared_ptr<Text> shape = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), m_generalTextFormat, Localization::getWString(L"ui.lobby.column_name"));
				headerSection->addChild(shape);
			}
			{ // Player count
				float2 columnSize(220, headerHeight);
				float2 columnPos = columnPosOffset;
				columnPosOffset.x += columnSize.x;

				float2 pos = columnPos + float2(padding, 0);
				float2 size = columnSize - float2(padding, 0);
				std::shared_ptr<Text> shape = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), m_generalTextFormat, Localization::getWString(L"ui.lobby.column_players"));
				headerSection->addChild(shape);
			}
			{ // Lobby Status (Open, Full, InMatch)
				float2 columnSize(150, headerHeight);
				float2 columnPos = columnPosOffset;
				columnPosOffset.x += columnSize.x;

				float2 pos = columnPos + float2(padding, 0);
				float2 size = columnSize - float2(padding, 0);
				std::shared_ptr<Text> shape = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), m_generalTextFormat, Localization::getWString(L"ui.lobby.column_status"));
				headerSection->addChild(shape);
			}
			{ // Settings state? (Default, Custom)
				float2 columnSize(170, headerHeight);
				float2 columnPos = columnPosOffset;
				columnPosOffset.x += columnSize.x;

				float2 pos = columnPos + float2(padding, 0);
				float2 size = columnSize - float2(padding, 0);
				std::shared_ptr<Text> shape = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), m_generalTextFormat, Localization::getWString(L"ui.lobby.column_settings"));
				headerSection->addChild(shape);
			}
			{ // GameMode (free for all, teams)
				float2 columnSize(200, headerHeight);
				float2 columnPos = columnPosOffset;
				columnPosOffset.x += columnSize.x;

				float2 pos = columnPos + float2(padding, 0);
				float2 size = columnSize - float2(padding, 0);
				std::shared_ptr<Text> shape = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), m_generalTextFormat, Localization::getWString(L"ui.lobby.column_game_mode"));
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
			m_serverList_joinButton = std::make_shared<Button>(GridPosition(float2(), size), m_buttonTextFormat, Localization::getWString(L"ui.lobby.join"));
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
			m_lobbyCreationSection = std::make_shared<WindowPanel>(GridPosition(float2(), sectionSize, HorAlign::Left, VerAlign::Top), Localization::getWString(L"ui.lobby.creation_title"), headerHeight);
			m_lobbyCreationSection->setTranslation(sectionPos);
			m_mainSection->addChild(m_lobbyCreationSection);
		}
		{ // create button
			float2 pos(0, 0);
			float2 size(150, 50);
			std::shared_ptr<Button> button = std::make_shared<Button>(GridPosition(pos, size, HorAlign::Center, VerAlign::Center), m_buttonTextFormat, Localization::getWString(L"ui.lobby.create"));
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
				m_lobbyCreation_name = std::make_shared<Input>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top), Localization::getWString(L"ui.lobby.name"));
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
				m_lobbyCreation_playerCapacity = std::make_shared<IntegerStepper>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top), descriptiveTextFormat, Localization::getWString(L"ui.lobby.players"), (int)m_lobbyCreationInfo.playerCapacity, 1, MAX_PLAYER_COUNT, 150.f);
				m_lobbyCreation_playerCapacity->setTranslation(10, itemOffset);
				bodySection->addChild(m_lobbyCreation_playerCapacity);
				itemOffset += size.y;
			}
			itemOffset += itemPadding;
			{ // visibility (public, private) ? (Checkbox)
				float2 pos(150, 0);
				float2 size(25, 25);
				m_lobbyCreation_visibility = std::make_shared<Checkbox>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top), descriptiveTextFormat, Localization::getWString(L"ui.lobby.private"), 150.f);
				m_lobbyCreation_visibility->setTranslation(10, itemOffset);
				m_lobbyCreation_visibility->setCheckedStatus(m_lobbyCreationInfo.isPrivate);
				bodySection->addChild(m_lobbyCreation_visibility);
				itemOffset += size.y;
			}
			itemOffset += itemPadding;
			{ // Settings (Default, Custom) (Checkbox)
				float2 pos(150, 0);
				float2 size(25, 25);
				m_lobbyCreation_customSettings = std::make_shared<Checkbox>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top), descriptiveTextFormat, Localization::getWString(L"ui.lobby.custom"), 150.f);
				m_lobbyCreation_customSettings->setTranslation(10, itemOffset);
				m_lobbyCreation_customSettings->setCheckedStatus(m_lobbyCreationInfo.isCustom);
				bodySection->addChild(m_lobbyCreation_customSettings);
				itemOffset += size.y;
			}
			itemOffset += itemPadding;
			{ // Game Mode (Free for all, Teams) (Dropdown)
				float2 pos(150, 0);
				float2 size(150 - 10 - 10, 40);
				m_lobbyCreation_gamemode = std::make_shared<DropDownSelection>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top), descriptiveTextFormat, smallDescriptiveTextFormat, Localization::getWString(L"ui.lobby.game_mode"), GAMEMODE_TYPE_STRING[1], 150.f);
				m_lobbyCreation_gamemode->setTranslation(10, itemOffset);
				for (size_t i = 2; i < (uint8_t)GameModeType::LENGTH; i++)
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
			m_lobbyFilterSection = std::make_shared<WindowPanel>(GridPosition(float2(), sectionSize, HorAlign::Left, VerAlign::Top), Localization::getWString(L"ui.lobby.filter_title"), headerHeight);
			m_lobbyFilterSection->setTranslation(sectionPos);
			m_mainSection->addChild(m_lobbyFilterSection);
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
				m_lobbyFilter_nameSearch = std::make_shared<Input>(GridPosition(float2(), size, HorAlign::Left, VerAlign::Top), Localization::getWString(L"ui.lobby.search_name"));
				m_lobbyFilter_nameSearch->setTranslation(10, itemOffset);
				bodySection->addChild(m_lobbyFilter_nameSearch);
				itemOffset += size.y + itemPadding + 20;
			}
			{ // Filter Settings (Default, Custom)
				float2 pos(200.f, 0);
				float2 size(25, 25);
				m_lobbyFilter_showCustom = std::make_shared<Checkbox>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top), descriptiveTextFormat, Localization::getWString(L"ui.lobby.show_custom"), 200.f);
				m_lobbyFilter_showCustom->setTranslation(10, itemOffset);
				m_lobbyFilter_showCustom->setCheckedStatus(m_lobbyFilterSettings.showCustom);
				bodySection->addChild(m_lobbyFilter_showCustom);
				itemOffset += size.y + itemPadding;
			}
			{ // show only open lobbies (not ongoing and not full)
				float2 pos(200.f, 0);
				float2 size(25, 25);
				m_lobbyFilter_showOpen = std::make_shared<Checkbox>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top), descriptiveTextFormat, Localization::getWString(L"ui.lobby.show_open"), 200.f);
				m_lobbyFilter_showOpen->setTranslation(10, itemOffset);
				m_lobbyFilter_showOpen->setCheckedStatus(m_lobbyFilterSettings.showOpen);
				bodySection->addChild(m_lobbyFilter_showOpen);
				itemOffset += size.y + itemPadding;
			}
			{ // Filter Game Mode (Free for all, Teams)
				float2 pos(150.f, 0);
				float2 size(sectionSize.x - 20 - 150.f, 40);
				m_lobbyFilter_gamemodes = std::make_shared<DropDownSelection>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top), descriptiveTextFormat, smallDescriptiveTextFormat, Localization::getWString(L"ui.lobby.game_modes"), GAMEMODE_FILTER_STRING[0], 150.f);
				m_lobbyFilter_gamemodes->setTranslation(10, itemOffset);
				for (size_t i = 1; i < (uint8_t)GameModeType::LENGTH; i++)
					m_lobbyFilter_gamemodes->addDropDownOption(GAMEMODE_FILTER_STRING[i], smallDescriptiveTextFormat);
				m_lobbyFilter_gamemodes->setSelectedOption(GAMEMODE_FILTER_STRING[(uint8_t)m_lobbyFilterSettings.gamemode]);
				bodySection->addChild(m_lobbyFilter_gamemodes);
				itemOffset += size.y + itemPadding;
			}
		}
	}
	//{ // Group Manager
	//	float2 size(450, 20.f * 2 + MAX_PLAYERS_LOBBY * 25.f + (MAX_PLAYERS_LOBBY - 1) * 20.f);
	//	m_groupManager = std::make_shared<PlayerGroupWidget>(GridPosition(float2(), size, HorAlign::Right, VerAlign::Bottom));
	//	m_groupManager->setTranslation(screenSize.x - 300, screenSize.y - 50.f);
	//}
}

void LobbyListUIState::init()
{

}

void LobbyListUIState::destruct()
{
}

void LobbyListUIState::update(double dt)
{
	CommonMenuFoundation::update(dt);

	if (GP::getInstance()->gamePadPressed(GamePadButton::B))
		m_backButton->setGamepadDown(true);
	if (m_backButton->checkMouseClick() || GP::getInstance()->gamePadReleased(GamePadButton::B))
	{
		m_backButton->setGamepadDown(false);
		pop_one(false);
	}

	if (Network::getInstance()->getLobbyManager().isConnectedToLobby()) {
		push<LobbyV2UIState>();
	}

	// update server list
	{
		//const std::vector<NetShared::LobbyInfo>& lobbyInfo = Network::getInstance()->m_lobbies;
		if (!m_lobbyListManager.isSearchingForLobbies()) {
			bool newEntriesReceived = false;
			if (m_lobbyListRefreshed) {
				m_lobbyListRefreshed = false;
				newEntriesReceived = true;
			}
			// handle lobby refreshing
			m_lobbyListAutoRefreshTimer += (float)dt;
			if (m_lobbyListAutoRefreshTimer > m_lobbyListAutoRefreshTime) {
				// reset timer
				m_lobbyListAutoRefreshTimer = 0;
				// refresh lobby search
				m_lobbyListManager.findLobbies();
				m_lobbyListRefreshed = true;
			}
			// update lobby items
			const std::vector<LobbyInfo>& lobbiesData = m_lobbyListManager.getLobbies();
			bool filterUpdated = (lobbiesData.size() > 0 && m_lobbyFilterSettingsUpdated);
			if (newEntriesReceived || filterUpdated) {
				m_lobbyFilterSettingsUpdated = false;
				updateLobbyListItems();
			}
		}

		// update join button
		int lobbySelection = m_serverList_scrollableList->getSelectedIndex();
		bool joinVisibility = (lobbySelection != -1 && m_lobbyListItems[lobbySelection]->getLobbyInfo().inLobby);
		m_serverList_joinButton->setVisibility(joinVisibility);
		m_serverList_joinButtonSymbol->setVisibility(joinVisibility && Controls::usingGamePad());
		if (GP::getInstance()->gamePadPressed(GamePadButton::A))
			m_serverList_joinButton->setGamepadDown(true);
		if (m_serverList_joinButton->checkMouseClick() || GP::getInstance()->gamePadReleased(GamePadButton::A)) {
			m_serverList_joinButton->setGamepadDown(false);
			if (joinVisibility) {
				const LobbyListItemInfo& lobby = m_lobbyListItems[lobbySelection]->getLobbyInfo();
				Network::getInstance()->getLobbyManager().joinLobby(lobby.lobbyId);
				//if (lobby.inLobby)
				//	Network::getInstance()->joinLobby(lobby.lobbyId);
				//else
				//	Network::getInstance()->spectateLobby(lobby.lobbyId);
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
			for (size_t i = 0; i < (uint8_t)GameModeType::LENGTH; i++)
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
				Network::getInstance()->getLobbyManager().createLobby(m_lobbyCreationInfo);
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
			for (size_t i = 0; i < (uint8_t)GameModeType::LENGTH; i++)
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

	//m_groupManager->updateInteraction(dt);
}

void LobbyListUIState::draw()
{
}

void LobbyListUIState::drawUI()
{
	Graphics2D::BeginDraw();

	CommonMenuFoundation::drawUI_background();
	m_title->render();
	m_backButton->render();

	m_mainSection->render();

	//m_groupManager->render();

	CommonMenuFoundation::drawUI_cursor();

	Graphics2D::EndDraw();
}

void LobbyListUIState::play()
{
	IO::get()->setMouseModeAbsolute();
	m_lobbyListManager.findLobbies();
	m_lobbyListRefreshed = true;
}

void LobbyListUIState::pause()
{
}

void LobbyListUIState::restart()
{
}
