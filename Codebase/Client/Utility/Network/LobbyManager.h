#pragma once
#include "ServerConnection.h"
#include "isteammatchmaking.h"
#include "LobbyCommon.h"

#include "GameClient.h"
#include "GameServer.h"

typedef CSteamID CLobbyID;

class LobbyManager
{
public:
	struct PlayerInfo {
		CSteamID m_steamId;
		ClientID m_clientId = CLIENT_ID_NULL;
		std::string m_name;
		bool m_readyState = false;
		float3 m_color;
		PlayerInfo(CSteamID steamId = k_steamIDNil) : m_steamId(steamId) {}
	};

private:

	/* Network Connection */
	std::unique_ptr<GameServer> m_gameServer;
	std::unique_ptr<GameClient> m_gameClient;

	/* Lobby */
	SteamAPICall_t m_steamCall_joinLobby = k_uAPICallInvalid;
	static const uint64 INVALID_LOBBY_ID = 0u;
	NetShared::LobbyCreationInfo m_activeLobbyCreationInfo;
	CLobbyID m_activeLobbyId = k_steamIDNil; // steam lobby id of joined lobby
	STEAM_CALLBACK(LobbyManager, OnLobbyCreated, LobbyCreated_t);
	STEAM_CALLBACK(LobbyManager, OnLobbyEnter, LobbyEnter_t);
	STEAM_CALLBACK(LobbyManager, OnLobbyDataUpdate, LobbyDataUpdate_t);

	std::vector<PlayerInfo> m_players;
	PlayerInfo* getPlayer(CSteamID steamId);

	STEAM_CALLBACK(LobbyManager, OnPersonaStateChange, PersonaStateChange_t);

	void updateLobbyMembers();

public:
	GameServer* getGameServer() const { return m_gameServer.get(); }
	GameClient* getGameClient() const { return m_gameClient.get(); }

	ClientID getClientId() const;
	CSteamID getSteamId() const;

	bool isInLobby() const;
	const std::vector<PlayerInfo>& getPlayers() const;

	void createLobby(const NetShared::LobbyCreationInfo& lobbyCreationInfo);
	void joinLobby(CLobbyID lobbyId);
	void leaveLobby();

	void update(double dt);

};