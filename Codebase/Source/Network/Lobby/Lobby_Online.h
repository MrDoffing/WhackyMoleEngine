#pragma once
#include "I_Lobby.h"
#include "LobbyID.h"
#include "isteammatchmaking.h"
#include "isteamuser.h"
#include "LobbyCommon.h"
#include "EventListener.h"
#include "TeamVariables.h"
#include "NetworkUtility.h"

typedef CSteamID CLobbyID;

class Lobby_Online : public I_Lobby, EventListener
{
public:
	enum ChatMessageType {
		SetPlayerTeam,
		RequestTimeLimit,
		RequestPlayerTeam,
		RequestPlayerColor,
		RequestBot,
		RequestSettings,
		ClearBots,
		AddBot,
		SyncBots,
		SyncTeamInfo,
		SetReadyState,
		RequestReadyState,
		SyncLobbySettings,
		StartCountdown,
		AbortCountdown,
		Connect,
		StartGame,
		Reset
	};

private:

	/* Lobby */
	LobbyStatus m_lobbyStatus = LobbyStatus::Healthy;
	std::string m_lobbyName;
	LobbyState m_lobbyState = LobbyState::Setup;
	float m_countdownTimerDuration = 4.f;
	float m_countdownTimer = m_countdownTimerDuration;
	SteamAPICall_t m_steamCall_joinLobby = k_uAPICallInvalid;
	static const uint64 INVALID_LOBBY_ID = 0u;
	LobbyCreationInfo m_activeLobbyCreationInfo;
	bool m_isCustom = true;
	bool m_isLockedSettings = false;
	bool m_enableTimeLimit = false;
	CLobbyID m_activeLobbyId = k_steamIDNil; // steam lobby id of joined lobby
	STEAM_CALLBACK(Lobby_Online, OnLobbyCreated, LobbyCreated_t);
	STEAM_CALLBACK(Lobby_Online, OnLobbyEnter, LobbyEnter_t);
	STEAM_CALLBACK(Lobby_Online, OnLobbyDataUpdate, LobbyDataUpdate_t);

	std::vector<LobbyPlayerInfo> m_lobbyPlayers;
	std::vector<LobbyPlayerInfo> m_botPlayers;

	std::vector<LobbyTeamInfo> m_lobbyTeams;
	void setupLobbyTeams();

	LobbySettings m_lobbySettings;
	bool m_sentMessage_startCountdown = false; // ensures only one message is sent until received.
	bool m_sentMessage_startGame = false; // ensures only one message is sent until received.
	bool m_sentMessage_connect = false; // ensures only one message is sent until received.

	STEAM_CALLBACK(Lobby_Online, OnPersonaStateChange, PersonaStateChange_t);
	STEAM_CALLBACK(Lobby_Online, OnLobbyChatMsg, LobbyChatMsg_t);

	void updateLobbyMembers();
	void syncLobbyMemberInfo();

	static std::vector<std::string> createBotNameList();
	std::wstring getRandomBotName() const;
	void addBot(std::wstring name, int teamIndex, TeamVariables::ColorType teamColor);

	void fixPlayerTeams();

	void getTeamForNewPlayer(int& team, TeamVariables::ColorType& color) const;

	void handleChatMessage(CSteamID steamIdSender, DataStream& message);
	
	void setLobbySettings(const LobbySettings& settings);

	/* Private Lobby Messages */

	void message_setTeam(CSteamID steamIdTarget, int teamIndex);
	void message_setReadyState(CSteamID steamIdTarget, bool readyState);
	void message_addBot(std::wstring name, int teamIndex, TeamVariables::ColorType teamColor);
	void message_clearBots();
	void message_syncBots();
	void message_syncTeamInfo();
	void message_syncLobbySettings(const LobbySettings& settings);
	void message_startCountdown();
	void message_abortCountdown();
	void message_connect();
	void message_startGame();
	void message_reset();

	/* ---------------------- */

	void onEvent(const Event* e) override;

	void clear();

public:
	std::string getLobbyName() const override;
	CLobbyID getLobbyId() const override;
	LobbyState getLobbyState() const override;
	const LobbySettings& getLobbySettings() const override;
	bool isSettingsLocked() const override;
	bool isCountdownActive() const override;
	size_t getCountdown() const override;

	CSteamID getLobbyOwner() const override;
	bool isLobbyOwner() const override;
	bool isInLobby() const override;
	LobbyStatus getStatus() const override;
	std::vector<LobbyPlayerInfo> getLobbyPlayers() const override;
	LobbyPlayerInfo* getLobbyPlayer(CSteamID steamId) override;
	std::vector<LobbyTeamInfo> getLobbyTeams() const override;

	void createLobby(const LobbyCreationInfo& lobbyCreationInfo) override;
	void joinLobby(CLobbyID lobbyId) override;
	void leaveLobby() override;

	void update(double dt) override;

	/* Public Lobby Messages */

	void requestTimeLimit(size_t duration) override;
	void requestTeam(int teamIndex) override;
	void requestColor(TeamVariables::ColorType color) override;
	void requestReadyState(bool readyState) override;
	void requestBot() override;
	void requestSettings(const LobbySettings& settings) override;

	/* --------------------- */

	Lobby_Online();
};