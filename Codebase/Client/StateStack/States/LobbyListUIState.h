#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"
#include "NetworkUtility.h"
#include "Client.h"
#include "CommonMenuFoundation.h"
#include "LobbyListManager.h"
#include "isteamfriends.h"

class LobbyListUIState : public StateItem, public CommonMenuFoundation
{
private:
	// Formats
	std::shared_ptr<TextFormat> m_buttonTextFormat;
	std::shared_ptr<TextFormat> m_generalTextFormat;

	// Drawables
	std::shared_ptr<Text> m_title;
	std::shared_ptr<Button> m_backButton;

	LobbyListManager m_lobbyListManager;
	const float m_lobbyListAutoRefreshTime = 2; // time between refreshes
	float m_lobbyListAutoRefreshTimer = 0;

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
	static LobbyListItemInfo createLobbyInfo(const LobbyInfo& lobbyInfo);
	std::vector<LobbyInfo> m_preLobbies; // used to check if new lobbies have changed anything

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
				wstr_status = L"In Match";
			else if (lobbyInfo.nrOfPlayers == lobbyInfo.nrOfMaxPlayers)
				wstr_status = L"Full";
			else
				wstr_status = L"Open";
			m_text_status->setText(wstr_status);
			m_text_settings->setText(lobbyInfo.lockedSettings ? L"Default" : L"Custom");
			std::wstring wstr_gamemode = L"None";
			if (lobbyInfo.gamemode == GameModeType::FreeForAll)
				wstr_gamemode = L"Free For All";
			else if (lobbyInfo.gamemode == GameModeType::Teams)
				wstr_gamemode = L"Teams";
			m_text_gamemode->setText(wstr_gamemode);
		}
		const LobbyListItemInfo& getlobbyInfo() const {
			return m_lobbyInfo;
		}

		LobbyListItem() {
			std::shared_ptr<TextFormat> generalTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 25.0f);
			generalTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
			generalTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

			float padding = 20;
			float columnOffset = 0;
			float columnHeight = 25;
			{ // name
				float columnWidth = 310;
				float2 pos(columnOffset + padding, 0);
				float2 size(columnWidth - padding, columnHeight);
				m_text_name = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), generalTextFormat, L"Name");
				columnOffset += columnWidth;
			}
			{ // players
				float columnWidth = 220;
				float2 pos(columnOffset + padding, 0);
				float2 size(columnWidth - padding, columnHeight);
				m_text_players = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), generalTextFormat, L"Players");
				columnOffset += columnWidth;
			}
			{ // status
				float columnWidth = 150;
				float2 pos(columnOffset + padding, 0);
				float2 size(columnWidth - padding, columnHeight);
				m_text_status = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), generalTextFormat, L"Status");
				columnOffset += columnWidth;
			}
			{ // settings
				float columnWidth = 170;
				float2 pos(columnOffset + padding, 0);
				float2 size(columnWidth - padding, columnHeight);
				m_text_settings = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), generalTextFormat, L"Settings");
				columnOffset += columnWidth;
			}
			{ // settings
				float columnWidth = 200;
				float2 pos(columnOffset + padding, 0);
				float2 size(columnWidth - padding, columnHeight);
				m_text_gamemode = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), generalTextFormat, L"Game Mode");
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

	std::vector<std::shared_ptr<LobbyListItem>> m_lobbyListItems;

	float2 m_serverListSectionPosition;
	float2 m_serverListSectionSize;
	std::shared_ptr<WindowPanel> m_serverListSection;
	std::shared_ptr<ScrollableList> m_serverList_scrollableList;
	std::shared_ptr<Button> m_serverList_joinButton;

	NetShared::LobbyCreationInfo m_lobbyCreationInfo;
	std::shared_ptr<WindowPanel> m_lobbyCreationSection;
	std::shared_ptr<Input> m_lobbyCreation_name;
	std::shared_ptr<IntegerStepper> m_lobbyCreation_playerCapacity;
	std::shared_ptr<Checkbox> m_lobbyCreation_visibility;
	std::shared_ptr<Checkbox> m_lobbyCreation_customSettings;
	const std::wstring GAMEMODE_TYPE_STRING[(uint8_t)GameModeType::LENGTH] = {
		L"None",
		L"Free For All",
		L"Teams"
	};
	std::shared_ptr<DropDownSelection> m_lobbyCreation_gamemode;
	std::shared_ptr<Button> m_lobbyCreation_createButton;

	const std::wstring GAMEMODE_FILTER_STRING[(uint8_t)GameModeType::LENGTH] = {
		L"All",
		L"Free For All",
		L"Teams"
	};
	struct LobbyFilter {
		std::wstring nameSearch;
		bool showCustom = true;
		bool showOpen = false;
		GameModeType gamemode = GameModeType::None; // None means to show all
	};
	LobbyFilter m_lobbyFilterSettings;
	bool m_lobbyFilterSettingsUpdated = false;
	std::shared_ptr<WindowPanel> m_lobbyFilterSection;
	std::shared_ptr<Input> m_lobbyFilter_nameSearch;
	std::shared_ptr<Checkbox> m_lobbyFilter_showCustom;
	std::shared_ptr<Checkbox> m_lobbyFilter_showOpen;
	std::shared_ptr<DropDownSelection> m_lobbyFilter_gamemodes;

	class PlayerGroupWidget : public UIComponent {
	private:
		bool m_inGroup = false;
		NetShared::GroupInfo m_groupInfo;

		std::shared_ptr<UIGroup> m_group;
		// background stuff
		std::shared_ptr<UIRectangle> m_footerBackground;
		std::shared_ptr<UIRectangle> m_headerBackground;
		std::shared_ptr<UIRectangle> m_bodyBackground;
		std::shared_ptr<Text> m_headerText;
		std::shared_ptr<Text> m_headerText_status;
		std::shared_ptr<Button> m_closeButton;
		std::shared_ptr<UIClipRegion> m_clipRegion;

		// open/close interaction
		bool m_open = false;
		float m_closeTimer = 1.f;
		const float CLOSING_DURATION = 0.3f;

		// in group
		std::shared_ptr<UIGroup> m_inGroupSection;
		std::shared_ptr<UIGroup> m_footerSection;
		std::shared_ptr<Button> m_leaveGroupButton;
		std::shared_ptr<Button> m_followGroupButton;
		std::shared_ptr<Text> m_memberNameTexts[MAX_PLAYERS_LOBBY];

		// no group
		std::shared_ptr<UIGroup> m_noGroupSection;
		std::shared_ptr<Button> m_createGroupButton;
		std::shared_ptr<Button> m_joinGroupButton;
		std::shared_ptr<Text> m_groupInputText;
		std::shared_ptr<DigitInput> m_groupInput;

	private:
		void draw(const D2D1::Matrix3x2F& transform) override {

		}
		void onRectChange(const D2D1_RECT_F& rect) override {
			D2D1_RECT_F headerRect = D2D1::RectF(rect.left, rect.top - 50.f, rect.right, rect.top);
			D2D1_RECT_F bodyRect = D2D1::RectF(rect.left, rect.top - 50.f, rect.right, rect.bottom + 50.f);
			m_bodyBackground->setGridPosition(bodyRect);
			m_headerBackground->setGridPosition(headerRect);
			m_headerText->setGridPosition(headerRect);
			m_headerText_status->setGridPosition(headerRect);
			m_clipRegion->setGridPosition(rect);
			m_closeButton->setTranslation(headerRect.right - 25.f / 2 - 25.f, (headerRect.top + headerRect.bottom) / 2);

			D2D1_RECT_F footerRect = D2D1::RectF(rect.left, rect.bottom, rect.right, rect.bottom + 50.f);
			m_footerBackground->setGridPosition(footerRect);
			m_footerBackground->getFillBrush().setLinearGradientPoints(float2(0, footerRect.top), float2(0, footerRect.bottom));
			//m_leaveGroupButton->setTranslation(rect.right - rect.left, rect.bottom - rect.top);
			m_leaveGroupButton->setTranslation(footerRect.right, footerRect.top);
			m_followGroupButton->setTranslation(footerRect.left, footerRect.top);

			m_noGroupSection->setTranslation((rect.right + rect.left) / 2, rect.top); // center, top
			m_inGroupSection->setTranslation(rect.left, rect.top); // left, top
			m_headerBackground->getFillBrush().setLinearGradientPoints(float2(0, headerRect.top), float2(0, headerRect.bottom));
		}

		void setGroupInfo(bool inGroup, const NetShared::GroupInfo& groupInfo) {
			if (inGroup) {
				{ // header
					std::wstring wstrGroupId = std::to_wstring(m_groupInfo.id);
					int digitCount = 4;
					int remainingZeros = digitCount - Clamp((int)wstrGroupId.length(), 0, digitCount);
					for (size_t i = 0; i < remainingZeros; i++)
						wstrGroupId.insert(wstrGroupId.begin(), L'0');
					std::wstring headerText = L"Group " + wstrGroupId + L" (" + std::to_wstring(m_groupInfo.nrOfMembers) + L"/" + std::to_wstring(ARRAYSIZE(m_groupInfo.members)) + L")";
					m_headerText->setText(headerText);
				}
				{ // status
					std::wstring gameStatusStr[(uint8_t)NetShared::GroupStatus::LENGTH] = {
						L"Browsing",
						L"Searching",
						L"In Lobby",
						L"In Game"
					};
					std::wstring statusStr = L"(" + gameStatusStr[(uint8_t)groupInfo.status] + L")";
					m_headerText_status->setText(statusStr);
				}
				{ // Players
					for (size_t i = 0; i < MAX_PLAYERS_LOBBY; i++)
					{
						bool isMember = (i < m_groupInfo.nrOfMembers);
						bool localPlayer = (m_groupInfo.members[i].clientId == Client::getInstance()->getClientId());
						m_memberNameTexts[i]->setText(isMember ? m_groupInfo.members[i].name : L"------");
						m_memberNameTexts[i]->setColor(localPlayer ? UIPalette::CarrotOrange : UIPalette::White);
					}
				}
			}
			else {
				m_headerText->setText(L"Group");
				m_headerText_status->setText(L"");
			}
		}

	public:
		void updateInteraction(double dt) {
			if (m_inGroup != Client::getInstance()->m_inGroup) {
				m_inGroup = Client::getInstance()->m_inGroup;
				m_noGroupSection->setVisibility(!m_inGroup);
				m_inGroupSection->setVisibility(m_inGroup);
				m_footerSection->setVisibility(m_inGroup);
			}
			if (m_inGroup) {
				m_groupInfo = Client::getInstance()->m_groupInfo;
			}
			setGroupInfo(m_inGroup, m_groupInfo);

			// Check open/close mouse trigger behaviour
			if (m_open) {
				if (!m_bodyBackground->checkMouseIntersection()) {
					m_open = false; // close
				}
			}
			else {
				if (m_headerBackground->checkMouseIntersection() || m_footerBackground->checkMouseIntersection()) {
					m_open = true; // open
				}
			}

			//if (m_closeButton->checkMouseClick()) {
			//	m_open = !m_open;
			//}
			m_closeTimer = Clamp<float>(m_closeTimer + (float)dt * (m_open ? -1.f : 1.f), 0.f, CLOSING_DURATION);
			D2D1_RECT_F rect = getLocalRect();
			float rectHeight = rect.bottom - rect.top;
			float closeAnimFactor = m_closeTimer / CLOSING_DURATION;
			m_group->setTranslation(0, rectHeight * closeAnimFactor);

			if (m_inGroup) {
				// in group
				if (m_leaveGroupButton->checkMouseClick()) {
					Client::getInstance()->leaveGroup();
				}
				if (m_followGroupButton->checkMouseClick()) {
					Client::getInstance()->followGroup();
				}
			}
			else {
				// no group
				if (m_open) {
					m_groupInput->updateInteraction(dt);
					if (m_createGroupButton->checkMouseClick()) {
						Client::getInstance()->createGroup();
					}
					if (m_joinGroupButton->checkMouseClick()) {
						Client::getInstance()->joinGroup((GroupID)m_groupInput->getInput());
					}
				}
			}
		}

		PlayerGroupWidget(GridPosition position) {
			std::shared_ptr<TextFormat> headerTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 25.0f);
			headerTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
			headerTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

			std::shared_ptr<TextFormat> headerTextFormat_rightAligned = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 25.0f);
			headerTextFormat_rightAligned->setTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
			headerTextFormat_rightAligned->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);


			std::shared_ptr<TextFormat> descriptiveTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 25.0f);
			descriptiveTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
			descriptiveTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

			std::shared_ptr<TextFormat> buttonTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
			buttonTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
			buttonTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

			m_bodyBackground = std::make_shared<UIRectangle>();
			m_bodyBackground->getFillBrush().setSolidColor(UIPalette::GameUI::SectionBackground);
			//m_bodyBackground->getFillBrush().setSolidColor(UIPalette::BlackPurple);
			m_bodyBackground->setSolidOutline(0xffffff, 2.5);
			m_bodyBackground->setRoundness(5.f);
			m_headerBackground = std::make_shared<UIRectangle>();
			m_headerBackground->setVerticalFillGradient(UIPalette::GameUI::SectionHeaderFadeBegin, UIPalette::GameUI::SectionHeaderFadeEnd);
			m_headerBackground->setSolidOutline(0xffffff, 2.5);
			m_headerBackground->setRoundness(5.f);
			m_headerText = std::make_shared<Text>(GridPosition(), headerTextFormat, L"Group");
			m_headerText->setTranslation(20, 0);
			m_headerText_status = std::make_shared<Text>(GridPosition(), headerTextFormat_rightAligned, L"(Status)");
			m_headerText_status->setTranslation(-20, 0);
			m_headerText_status->setColor(Color(0x909090, 1.f));
			m_closeButton = std::make_shared<Button>(GridPosition(float2(), float2(25, 25)), buttonTextFormat, L"V");
			m_clipRegion = std::make_shared<UIClipRegion>();

			m_footerBackground = std::make_shared<UIRectangle>(GridPosition());
			m_footerBackground->setSolidOutline(UIPalette::White, 2.5f);
			m_footerBackground->setVerticalFillGradient(UIPalette::Purple, UIPalette::DarkPurple);
			m_footerBackground->setRoundness(5.f);

			{ // no group section
				float offset = 20;
				m_noGroupSection = std::make_shared<UIGroup>();
				{ // create button
					float2 size(150, 50);
					float2 pos(0, offset);
					m_createGroupButton = std::make_shared<Button>(GridPosition(float2(), size, HorAlign::Center, VerAlign::Top), buttonTextFormat, L"Create");
					m_createGroupButton->setTranslation(pos);
					m_noGroupSection->addChild(m_createGroupButton);
					offset += size.y + 10;
				}
				{ // join button
					float2 size(150, 50);
					float2 pos(0, offset);
					m_joinGroupButton = std::make_shared<Button>(GridPosition(float2(), size, HorAlign::Center, VerAlign::Top), buttonTextFormat, L"Join");
					m_joinGroupButton->setTranslation(pos);
					m_noGroupSection->addChild(m_joinGroupButton);
					offset += size.y + 10;
				}
				{ // outline background
					float padding = 10.f;
					offset += padding;
					float2 size(300 - 20 * 2, 25 + 10 + 30 + padding * 2);
					float2 pos(0, offset - padding);
					std::shared_ptr<UIRectangle> outline = std::make_shared<UIRectangle>(GridPosition(float2(), size, HorAlign::Center, VerAlign::Top));
					outline->setTranslation(pos);
					m_noGroupSection->addChild(outline);
					outline->getFillBrush().setSolidColor(UIPalette::Transparent);
					outline->setSolidOutline(UIPalette::White, 2.5);
					outline->setRoundness(5.f);
				}
				{ // input descriptor text
					float2 size(100, 25);
					float2 pos(0, offset);
					m_groupInputText = std::make_shared<Text>(GridPosition(float2(), float2(100, 25), HorAlign::Center, VerAlign::Top), descriptiveTextFormat, L"Group ID");
					m_groupInputText->setTranslation(pos);
					m_noGroupSection->addChild(m_groupInputText);
					offset += size.y + 10;
				}
				{ // group id input
					float height = 30.f;
					float2 pos(0, offset);
					m_groupInput = std::make_shared<DigitInput>(4, height);
					D2D1_RECT_F rect = m_groupInput->getLocalRect();
					m_groupInput->setTranslation(pos + float2(-(rect.right - rect.left) / 2, 0));
					m_noGroupSection->addChild(m_groupInput);
					offset += height + 10;
				}
				m_noGroupSection->addChild(m_noGroupSection);
			}
			{ // in group
				m_inGroupSection = std::make_shared<UIGroup>();
				m_inGroupSection->setVisibility(false);
				{ // players
					for (size_t i = 0; i < ARRAYSIZE(m_memberNameTexts); i++)
					{
						m_memberNameTexts[i] = std::make_shared<Text>(GridPosition(float2(), float2(300, 25), HorAlign::Left, VerAlign::Top), headerTextFormat, L"");
						m_memberNameTexts[i]->setTranslation(20, 20.f + (25.f + 20.f) * i);
						m_inGroupSection->addChild(m_memberNameTexts[i]);
					}
				}
				m_footerSection = std::make_shared<UIGroup>();
				m_footerSection->setVisibility(false);
				m_footerBackground->addChild(m_footerSection);
				{ // leave button
					float2 size(150, 30);
					float2 pos(-20, 25);
					m_leaveGroupButton = std::make_shared<Button>(GridPosition(pos, size, HorAlign::Right, VerAlign::Center), buttonTextFormat, L"Leave");
					m_footerSection->addChild(m_leaveGroupButton);
				}
				{ // follow button
					float2 size(150, 30);
					float2 pos(20, 25);
					m_followGroupButton = std::make_shared<Button>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), buttonTextFormat, L"Follow");
					m_footerSection->addChild(m_followGroupButton);
				}
			}

			setGridPosition(position);

			m_group = std::make_shared<UIGroup>();
			UINode::addChild(m_group);
			UINode::addChild(m_footerBackground);
			m_group->addChild(m_bodyBackground);
			m_group->addChild(m_headerBackground);
			m_group->addChild(m_headerText);
			m_group->addChild(m_headerText_status);
			//m_group->addChild(m_closeButton);
			m_group->addChild(m_clipRegion);
			m_clipRegion->addChild(m_noGroupSection);
			m_clipRegion->addChild(m_inGroupSection);
		}
	};

	std::shared_ptr<PlayerGroupWidget> m_groupManager;

	// Returns true if main string contains sub string.
	static bool checkForSubString(std::wstring mainStr, std::wstring subStr, bool caseSensitive);
	void updateLobbyListItems();

public:
	LobbyListUIState();

	void init() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};