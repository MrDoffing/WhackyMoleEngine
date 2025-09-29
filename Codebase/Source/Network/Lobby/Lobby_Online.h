#pragma once
#include "I_LobbyMatch.h"
#include "I_LobbyCallback.h"
#include "LobbyID.h"
#include "isteammatchmaking.h"
#include "isteamuser.h"
#include "isteamfriends.h"
#include "LobbyCommon.h"
#include "EventListener.h"
#include "TeamVariables.h"
#include "NetworkUtility.h"

class Lobby_Online : public I_LobbyMatch, public I_LobbyCallback, EventListener
{
public:
	enum ChatMessageType {
		SetPlayerTeam,
		SetTeamColor,
		SetTeamName,
		RequestTimeLimit,
		RequestPlayerTeam,
		RequestPlayerColor,
		RequestBot,
		RequestSettings,
		RequestKickPlayer,
		RequestKickBot,
		ClearBots,
		AddBot,
		RemoveBot,
		SyncBots, // Keep
		SyncTeamInfo, // Keep
		SyncMembers, // Keep
		SetReadyState,
		RequestReadyState,
		StartCountdown,
		AbortCountdown,
		Connect,
		StartGame,
		Reset
	};

private:

	LobbyBasic m_lobbyBasic;

	/* Lobby */
	std::string m_lobbyName;
	LobbyState m_lobbyState = LobbyState::Setup;
	float m_countdownTimerDuration = 3.f;
	float m_countdownTimer = m_countdownTimerDuration;
	SteamAPICall_t m_steamCall_joinLobby = k_uAPICallInvalid;
	static const uint64 INVALID_LOBBY_ID = 0u;
	LobbyCreationInfo m_activeLobbyCreationInfo;
	bool m_isCustom = true;
	bool m_isLockedSettings = false;
	bool m_enableTimeLimit = false;
	bool m_isOwner = false;

	bool m_sentMessage_startCountdown = false; // ensures only one message is sent until received.
	bool m_sentMessage_startGame = false; // ensures only one message is sent until received.
	bool m_sentMessage_connect = false; // ensures only one message is sent until received.

	bool m_sync_teams = false;
	bool m_sync_bots = false;
	bool m_sync_members = false;

	/* I_LobbyCallback Interface */
	void OnLobbyCreated(LobbyCreated_t* pCallback, bool bIOFailure) override;
	void OnLobbyEnter(LobbyEnter_t* pCallback) override;
	void OnLobbyChatMsg(LobbyChatMsg_t* pCallback) override;
	void OnLobbyChatUpdate(LobbyChatUpdate_t* pCallback) override;
	void OnLobbyDataUpdate(LobbyDataUpdate_t* pCallback) override;
	void OnPersonaStateChange(PersonaStateChange_t* pCallback) override;

	void onLobbyDataUpdate();
	void onMemberUpdate(CSteamID steamId);
	void onMemberJoined(CSteamID steamId);
	void onMemberLeft(CSteamID steamId);
	void onMemberChangeName(CSteamID steamId);
	void onOwnerMigration(bool isNewOwner);

	//void syncLobbyMemberInfo();
	void initLobbyBasic(const LobbySettings& settings);

	void handleChatMessage(CSteamID steamIdSender, DataStream& message);
	
	void setLobbySettings(const LobbySettings& settings);
	void writeSettingsToLobbyData(const LobbySettings& settings) const;
	LobbySettings readSettingsFromLobbyData(const DataDictionary& dict) const;

	/* Private Lobby Messages */

	void message_setTeam(CSteamID steamIdTarget, int teamIndex);
	void message_setTeamColor(int teamIndex, int teamColor);
	void message_setTeamName(int teamIndex, std::wstring teamName);
	void message_setReadyState(CSteamID steamIdTarget, bool readyState);
	void message_addBot(std::wstring name, int teamIndex, TeamVariables::ColorType teamColor);
	void message_removeBot(std::wstring name);
	void message_clearBots();
	void message_syncBots();
	void message_syncTeamInfo();
	void message_syncMembers();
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
	LobbyState getLobbyState() const override;
	const LobbySettings& getLobbySettings() const override;
	bool isSettingsLocked() const override;
	bool isCountdownActive() const override;
	size_t getCountdown() const override;

	CSteamID getLobbyOwner() const override;
	bool isLobbyOwner() const override;
	std::vector<LobbyPlayerInfo> getLobbyPlayers() const override;
	LobbyPlayerInfo* getLobbyPlayer(CSteamID steamId) override;
	std::vector<LobbyTeamInfo> getLobbyTeams() const override;

	void createLobby(const LobbyCreationInfo& lobbyCreationInfo) override;
	void joinLobby(CLobbyID lobbyId) override;
	void leaveLobby() override;

	void update(float dt) override;

	/* Public Lobby Messages */

	void requestTimeLimit(size_t duration) override;
	void requestTeam(int teamIndex) override;
	void requestColor(TeamVariables::ColorType color) override;
	void requestReadyState(bool readyState) override;
	void requestBot() override;
	void requestSettings(const LobbySettings& settings) override;
	void requestKickPlayer(CSteamID steamId) override;
	void requestKickBot(std::wstring botName) override;

	/* --------------------- */

	Lobby_Online();
};