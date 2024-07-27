#pragma once
#include "ServerConnection.h"
#include "isteammatchmaking.h"
#include "isteamuser.h"
#include "LobbyCommon.h"

//#include "GameClient.h"
//#include "GameServer.h"

typedef CSteamID CLobbyID;

class LobbyManager
{
public:
	enum ChatMessageType {
		SetTeam,
		RequestTeam,
		SetReadyState,
		RequestReadyState,
		SyncLobbySettings,
		StartCountdown,
		AbortCountdown,
		StartGame
	};

	enum LobbyState {
		Setup,
		Countdown,
		Start
	};

	struct LobbyPlayerInfo {
		CSteamID m_steamId;
		std::string m_name;
		bool m_readyState = false;
		int m_teamIndex = -1;
		float3 m_teamColor;
		void setTeam(int teamIndex) {
			TeamColors colors;
			if (teamIndex >= 0 && teamIndex < colors.nrOfColors) {
				m_teamIndex = teamIndex;
				m_teamColor = colors.m_colorList[teamIndex];
			}
		}
		LobbyPlayerInfo(CSteamID steamID = k_steamIDNil) : m_steamId(steamID) {}
	};

private:

	/* Network Connection */
	//std::unique_ptr<GameServer> m_gameServer;
	//std::unique_ptr<GameClient> m_gameClient;

	/* Lobby */
	std::string m_lobbyName;
	LobbyState m_lobbyState = LobbyState::Setup;
	const float m_countdownTimerDuration = 4.f;
	float m_countdownTimer = m_countdownTimerDuration;
	SteamAPICall_t m_steamCall_joinLobby = k_uAPICallInvalid;
	static const uint64 INVALID_LOBBY_ID = 0u;
	NetShared::LobbyCreationInfo m_activeLobbyCreationInfo;
	CLobbyID m_activeLobbyId = k_steamIDNil; // steam lobby id of joined lobby
	STEAM_CALLBACK(LobbyManager, OnLobbyCreated, LobbyCreated_t);
	STEAM_CALLBACK(LobbyManager, OnLobbyEnter, LobbyEnter_t);
	STEAM_CALLBACK(LobbyManager, OnLobbyDataUpdate, LobbyDataUpdate_t);

	std::vector<LobbyPlayerInfo> m_lobbyPlayers;
	LobbyPlayerInfo* getLobbyPlayer(CSteamID steamId);

	NetShared::LobbySettings m_lobbySettings;

	STEAM_CALLBACK(LobbyManager, OnPersonaStateChange, PersonaStateChange_t);
	STEAM_CALLBACK(LobbyManager, OnLobbyChatMsg, LobbyChatMsg_t);

	bool isLobbyOwner() const;

	void updateLobbyMembers();
	void syncLobbyMemberInfo();

	int getTeamForNewPlayer() const;

	void handleChatMessage(CSteamID steamIdSender, DataStream& message);

	/* Private Lobby Messages */

	void message_setTeam(CSteamID steamIdTarget, int teamIndex);
	void message_setReadyState(CSteamID steamIdTarget, bool readyState);
	void message_syncLobbySettings(const NetShared::LobbySettings& settings);
	void message_startCountdown();
	void message_abortCountdown();
	void message_startGame();

	/* ---------------------- */

public:

	std::string getLobbyName() const;
	LobbyState getLobbyState() const;
	const NetShared::LobbySettings& getLobbySettings() const;
	void setLobbySettings(const NetShared::LobbySettings& settings);

	CSteamID getSteamId() const;

	bool isInLobby() const;
	const std::vector<LobbyPlayerInfo>& getLobbyPlayers() const;

	void createLobby(const NetShared::LobbyCreationInfo& lobbyCreationInfo);
	void joinLobby(CLobbyID lobbyId);
	void leaveLobby();

	void update(double dt);

	/* Public Lobby Messages */

	void message_requestTeam(int teamIndex);
	void message_requestReadyState(bool readyState);

	/* --------------------- */

};