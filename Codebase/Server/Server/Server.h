#pragma once
#include "Lobby.h"
#include "ClientGroup.h"
#include "Matchmaking.h"
#include "Network.h"

#define SERVER_TICK_RATE 60.0
#define LOBBY_ERASE_DELAY 5.f // seconds for lobby until it is removed if empty.

class Server : public Network
{
private:
	/* Server status */
	//bool m_alive;

	/* Vectors */
	std::vector<std::shared_ptr<Lobby>> m_lobbys;
	std::vector<std::shared_ptr<GameClientConnection>> m_clients;
	std::vector<std::shared_ptr<ClientGroup>> m_clientGroups;

	/* Matchmaking */
	std::vector<Matchmaking::ClientItem> m_matchmaking_clients;
	std::vector<Matchmaking::GroupItem> m_matchmaking_groups;

	/* Network TCP */
	//sf::TcpListener m_receiverListenSocket;
	//sf::TcpListener m_senderListenSocket;
	//std::shared_ptr<sf::UdpSocket> m_udpSocket;
	//std::deque<ClientToServer::CSM> m_receivedMessages; //Vector of received packages
	//std::mutex m_receiveMutex; //Thread that only works with receiving packages
	//std::mutex m_newClientMutex;

	/* Network UDP */
	//std::shared_ptr<std::thread> m_udpThread = nullptr;
	//sf::SocketSelector m_udpSelector;
	//bool m_udpThreadStarted = false;
	
	/* Package handling */
	//void handlePackage(ClientToServer::CSM);
	//void handlePackageDeque();

	/* Lobby functions */
	// Creates lobby and returns lobby id. Returns -1 if failed.
	int createLobby(NetShared::LobbyCreationInfo lobbyCreationInfo = NetShared::LobbyCreationInfo());
	bool removeLobby(int id);
	std::shared_ptr<Lobby> getLobby(int lobbyId);
	void handleJoinRequest(const std::shared_ptr<GameClientConnection>& client, int lobbyId);

	/* Group Functions */
	std::shared_ptr<ClientGroup> getGroup(GroupId gid) const;
	GroupId newGroupId() const;
	std::shared_ptr<ClientGroup> createGroup(std::shared_ptr<GameClientConnection> client);
	bool removeGroup(GroupId gid);

	/* Client Functions */
	//void acceptClient();
	//int createNewClientID();
	//void activateClientThread(std::shared_ptr<GameClientConnection> client);
	//bool removeClient(ClientId idToRemove);
	std::shared_ptr<GameClientConnection> getClient(ClientId clientId);
	//uint8_t getClientVectorIndex(std::shared_ptr<GameClientConnection> client) const;

	//Receive message and put on a stack
	//void receiveMessage(std::shared_ptr<GameClientConnection> client);
	//void receiveUdpMessage();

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

	//Send a message
	//void sendMessageForThread(std::shared_ptr<ServerClient> client);

	void onConnect(std::shared_ptr<ClientConnection> client) override;
	void onDisconnect(std::shared_ptr<ClientConnection> client) override;
	void onMessage(const std::shared_ptr<ClientConnection>& clientConnection, int id, sf::Packet receivedPacket) override;

public:
	//Constructor
	Server();

	//Destructor
	~Server();

	//Run
	void run(double dt);

	//Imgui
	void imguiProperties();

	////Is the server live?
	//bool isAlive() const;
};