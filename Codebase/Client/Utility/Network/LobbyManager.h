#pragma once
#include "ServerConnection.h"
#include "isteammatchmaking.h"

#include "GameClient.h"
#include "GameServer.h"

typedef CSteamID CLobbyID;

class LobbyManager
{
private:

	std::unique_ptr<GameServer> m_gameServer;
	std::unique_ptr<GameClient> m_gameClient;

	/* Lobby */
	SteamAPICall_t m_steamCall_joinLobby = k_uAPICallInvalid;
	static const uint64 INVALID_LOBBY_ID = 0u;
	NetShared::LobbyCreationInfo m_activeLobbyCreationInfo;
	CLobbyID m_activeLobbyId; // steam lobby id of joined lobby
	STEAM_CALLBACK(LobbyManager, OnLobbyCreated, LobbyCreated_t);
	STEAM_CALLBACK(LobbyManager, OnLobbyEnter, LobbyEnter_t);
	STEAM_CALLBACK(LobbyManager, OnLobbyDataUpdate, LobbyDataUpdate_t);

public:

	void createLobby(const NetShared::LobbyCreationInfo& lobbyCreationInfo);
	void joinLobby(CLobbyID lobbyId);
	void leaveLobby();

};