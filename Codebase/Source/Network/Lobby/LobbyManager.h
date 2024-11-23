#pragma once
#include "LobbyID.h"
#include "isteammatchmaking.h"
#include "isteamuser.h"
#include "LobbyCommon.h"
#include "EventListener.h"
#include "TeamColors.h"
#include "NetworkUtility.h"

typedef CSteamID CLobbyID;

class LobbyManager : EventListener
{
public:
	enum ChatMessageType {
		SetPlayerTeam,
		RequestPlayerTeam,
		RequestBot,
		ClearBots,
		AddBot,
		SyncBots,
		SetReadyState,
		RequestReadyState,
		SyncLobbySettings,
		StartCountdown,
		AbortCountdown,
		Connect,
		StartGame,
		Reset
	};

	enum LobbyState {
		Setup,
		Countdown,
		Connecting,
		InGame
	};

	struct LobbyPlayerInfo {
		CSteamID m_steamId;
		bool m_isBot = false;
		std::wstring m_name;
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

	struct BotInfo {
		std::wstring m_name;
		int m_teamIndex;
	};

private:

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
	std::vector<LobbyPlayerInfo> m_botPlayers;

	LobbySettings m_lobbySettings;
	bool m_sentMessage_startGame = false; // ensures only one message is sent until received.

	STEAM_CALLBACK(LobbyManager, OnPersonaStateChange, PersonaStateChange_t);
	STEAM_CALLBACK(LobbyManager, OnLobbyChatMsg, LobbyChatMsg_t);

	void updateLobbyMembers();
	void syncLobbyMemberInfo();

	void addBot(std::wstring name, int teamIndex);

	void fixPlayerTeams();

	int getTeamForNewPlayer() const;

	void handleChatMessage(CSteamID steamIdSender, DataStream& message);

	/* Private Lobby Messages */

	void message_setTeam(CSteamID steamIdTarget, int teamIndex);
	void message_setReadyState(CSteamID steamIdTarget, bool readyState);
	void message_addBot(std::wstring name, int teamIndex);
	void message_clearBots();
	void message_syncBots();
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

	std::string getLobbyName() const;
	LobbyState getLobbyState() const;
	const LobbySettings& getLobbySettings() const;
	void setLobbySettings(const LobbySettings& settings);

	CSteamID getSteamId() const;

	CSteamID getLobbyOwner() const;
	bool isLobbyOwner() const;
	bool isInLobby() const;
	std::vector<LobbyPlayerInfo> getLobbyPlayers() const;
	LobbyPlayerInfo* getLobbyPlayer(CSteamID steamId);

	void createLobby(const NetShared::LobbyCreationInfo& lobbyCreationInfo);
	void joinLobby(CLobbyID lobbyId);
	void leaveLobby();

	void update(double dt);

	/* Public Lobby Messages */

	void message_requestTeam(int teamIndex);
	void message_requestReadyState(bool readyState);
	void message_requestBot();

	/* --------------------- */

	LobbyManager();
};

inline DataStream& operator <<(DataStream& packet, const LobbyManager::BotInfo& data)
{
	return packet << data.m_name << data.m_teamIndex;
}

inline DataStream& operator >>(DataStream& packet, LobbyManager::BotInfo& data)
{
	return packet >> data.m_name >> data.m_teamIndex;
}