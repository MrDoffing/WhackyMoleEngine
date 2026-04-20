#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"
#include "NetworkUtility.h"
#include "Network.h"
#include "CommonMenuFoundation.h"
#include "LobbyListManager.h"
#include "isteamfriends.h"
#include "Localization.h"
#include "GroupMatchmakingWidget.h"

class LobbyListItem;
class PasswordWindowPopup;
class PlayerGroupWidget;

class LobbyListUIState : public StateItem, public CommonMenuFoundation
{
private:
	// Formats
	std::shared_ptr<TextFormat> m_buttonTextFormat;
	std::shared_ptr<TextFormat> m_generalTextFormat;

	// Drawables
	std::shared_ptr<Text> m_title;

	LobbyListManager m_lobbyListManager;
	const float m_lobbyListAutoRefreshTime = 2; // time between refreshes
	float m_lobbyListAutoRefreshTimer = 0;
	bool m_lobbyListRefreshed = false;

	bool m_passwordWindowPopup_querying = false; // is waiting for popup answer
	CLobbyID m_passwordWindowPopup_queriedLobby;
	std::string m_passwordWindowPopup_expectedPassword;
	std::shared_ptr<UIGroup> m_passwordWindowPopup_group;
	std::shared_ptr<PasswordWindowPopup> m_passwordWindowPopup;
	void requestPasswordQuery(CLobbyID lobbyId, const std::string& expectedPassword);

	std::vector<std::shared_ptr<LobbyListItem>> m_lobbyListItems;

	std::shared_ptr<UIGroup> m_mainSection; // contains all UI for state

	float2 m_serverListSectionPosition;
	float2 m_serverListSectionSize;
	std::shared_ptr<WindowPanel> m_serverListSection;
	std::shared_ptr<ScrollableList> m_serverList_scrollableList;
	std::shared_ptr<Button> m_serverList_joinButton;
	std::shared_ptr<SVGLoader> m_serverList_joinButtonSymbol;

	LobbyCreationInfo m_lobbyCreationInfo;
	std::shared_ptr<WindowPanel> m_lobbyCreationSection;
	std::shared_ptr<Input> m_lobbyCreation_name;
	std::shared_ptr<Input> m_lobbyCreation_password;
	std::shared_ptr<Checkbox> m_lobbyCreation_visibility;
	std::shared_ptr<Checkbox> m_lobbyCreation_lockedSettings;
	const std::wstring GAMEMODE_TYPE_STRING[(uint8_t)GameModeType::LENGTH] = {
		L"None",
		L"FFA 4P",
		L"FFA 8P",
		L"Teams 4v4",
		L"Teams 2v2v2v2",
		L"Adventure",
	};
	const std::wstring GAMEMODE_FILTER_STRING[(uint8_t)GameModeType::LENGTH] = {
		L"All",
		L"FFA 4P",
		L"FFA 8P",
		L"Teams 4v4",
		L"Teams 2v2v2v2"
		L"Adventure"
	};
	std::shared_ptr<DropDownSelection> m_lobbyCreation_gamemode;
	std::shared_ptr<Button> m_lobbyCreation_createButton;
	std::shared_ptr<SVGLoader> m_lobbyCreation_createButtonSymbol;

	struct LobbyFilter {
		std::wstring nameSearch;
		bool showOpen = false;
		GameModeType gamemode = GameModeType::None; // None means to show all
	};
	LobbyFilter m_lobbyFilterSettings;
	bool m_lobbyFilterSettingsUpdated = false;
	std::shared_ptr<WindowPanel> m_lobbyFilterSection;
	std::shared_ptr<Input> m_lobbyFilter_nameSearch;
	std::shared_ptr<Checkbox> m_lobbyFilter_showOpen;
	std::shared_ptr<DropDownSelection> m_lobbyFilter_gamemodes;

	std::shared_ptr<GroupMatchmakingWidget> m_groupMatchmakingWidget;

	// Returns true if main string contains sub string.
	static bool checkForSubString(std::wstring mainStr, std::wstring subStr, bool caseSensitive);
	void updateLobbyListItems();

public:
	LobbyListUIState();

	void init() override;
	void destruct() override;
	void update(float dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};