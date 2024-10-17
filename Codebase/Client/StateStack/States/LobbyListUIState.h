#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"
#include "NetworkUtility.h"
#include "Client.h"
#include "CommonMenuFoundation.h"
#include "LobbyListManager.h"
#include "isteamfriends.h"

class LobbyListItem;
class PlayerGroupWidget;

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
	bool m_lobbyListRefreshed = false;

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
	std::shared_ptr<SVGLoader> m_serverList_joinButtonSymbol;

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
	std::shared_ptr<SVGLoader> m_lobbyCreation_createButtonSymbol;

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