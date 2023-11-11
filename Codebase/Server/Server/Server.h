#pragma once
#include "Lobby.h"
#include "ClientGroup.h"
#include "Matchmaking.h"
#include "Network.h"
#include "NetworkIdSystem.h"

#define SERVER_TICK_RATE 30.0
#define LOBBY_ERASE_DELAY 5.f // seconds for lobby until it is removed if empty.

class Server : public Network
{
private:
	/* Vectors */
	std::vector<std::shared_ptr<Lobby>> m_lobbys;
	const size_t m_lobbiesCapacity = 128;
	std::vector<std::shared_ptr<GameClientConnection>> m_clients;
	std::vector<std::shared_ptr<ClientGroup>> m_clientGroups;
	const size_t m_clientGroupsCapacity = 10000ull;

	/* Matchmaking */
	std::vector<Matchmaking::ClientItem> m_matchmaking_clients;
	std::vector<Matchmaking::GroupItem> m_matchmaking_groups;

	/* Lobby functions */
	// Creates lobby and returns lobby id. Returns LOBBY_ID_NULL if failed.
	LobbyID createLobby(NetShared::LobbyCreationInfo lobbyCreationInfo = NetShared::LobbyCreationInfo());
	bool removeLobby(LobbyID id);
	std::shared_ptr<Lobby> getLobby(LobbyID lobbyId);
	void handleJoinRequest(const std::shared_ptr<GameClientConnection>& client, LobbyID lobbyId);

	/* Group Functions */
	std::shared_ptr<ClientGroup> getGroup(GroupID gid) const;
	GroupID newGroupId() const;
	std::shared_ptr<ClientGroup> createGroup(std::shared_ptr<GameClientConnection> client);
	bool removeGroup(GroupID gid);

	/* Network Id Generator System */
	NetworkIdSystem m_netIdSys;

	/* Client Functions */
	std::shared_ptr<GameClientConnection> getClient(ClientID clientId);

	// Matchmaking
	bool findMatchmakingClient(int& index, const std::shared_ptr<GameClientConnection>& client);
	bool findMatchmakingGroup(int& index, const std::shared_ptr<ClientGroup>& group);
	void connectToMatchmaking(const std::shared_ptr<GameClientConnection>& client, const MatchmakingSearchInfo& info);
	void connectToMatchmaking(const std::shared_ptr<ClientGroup>& group, const MatchmakingSearchInfo& info);
	void disconnectFromMatchmaking(const std::shared_ptr<GameClientConnection>& client);
	void disconnectFromMatchmaking(const std::shared_ptr<ClientGroup>& group);
	void handleJoinMatchmakingRequest(const std::shared_ptr<GameClientConnection>& client, const MatchmakingSearchInfo& info);
	void handleLeaveMatchmakingRequest(const std::shared_ptr<GameClientConnection>& client);
	void updateMatchmaking(double dt);
	void simulateMatchmaking();
	NetShared::LobbyCreationInfo createLobbyInfo(MatchmakeGamemodeType type) const;

	void onConnect(std::shared_ptr<ClientConnection> client) override;
	void onDisconnect(std::shared_ptr<ClientConnection> client) override;
	void onMessage(const std::shared_ptr<ClientConnection>& clientConnection, int id, DataStream receivedPacket) override;

public:
	//Constructor
	Server();

	//Destructor
	~Server();

	//Run
	void run(double dt);

	//Imgui
	void imguiProperties();
};