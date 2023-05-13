#pragma once
#include "Lobby.h"
#include "ClientGroup.h"

#define SERVER_TICK_RATE 60.0

class Server
{
private:
	/* Server status */
	bool m_alive;

	/* Vectors */
	std::vector<std::shared_ptr<Lobby>> m_lobbys;
	std::vector<std::shared_ptr<GameClientConnection>> m_clients;
	std::vector<std::shared_ptr<ClientGroup>> m_clientGroups;

	/* Network TCP */
	sf::TcpListener m_receiverListenSocket;
	sf::TcpListener m_senderListenSocket;
	std::shared_ptr<sf::UdpSocket> m_udpSocket;
	std::deque<ClientToServer::CSM> m_receivedMessages; //Vector of received packages
	std::mutex m_receiveMutex; //Thread that only works with receiving packages
	std::mutex m_newClientMutex;

	/* Network UDP */
	std::shared_ptr<std::thread> m_udpThread = nullptr;
	sf::SocketSelector m_udpSelector;
	bool m_udpThreadStarted = false;

	/* Package handling */
	void handlePackage(ClientToServer::CSM);
	void handlePackageDeque();

	/* Lobby functions */
	// Creates lobby and returns lobby id. Returns -1 if failed.
	int createLobby(NetShared::LobbyCreationInfo lobbyCreationInfo = NetShared::LobbyCreationInfo());
	bool removeLobby(int id);
	void joinLobby(std::shared_ptr<GameClientConnection> client, int lobbyId);
	void spectateLobby(std::shared_ptr<GameClientConnection> client, int lobbyId);

	/* Group Functions */
	std::shared_ptr<ClientGroup> getGroup(GroupId gid) const;
	GroupId newGroupId() const;
	GroupId createGroup(std::shared_ptr<GameClientConnection> client);
	bool joinGroup(GroupId gid, std::shared_ptr<GameClientConnection> client);
	bool removeGroup(GroupId gid);
	bool removeClientFromGroup(GroupId gid, std::shared_ptr<GameClientConnection> client, NetShared::LeaveGroupCause leaveCause);

	/* Client Functions */
	void acceptClient();
	int createNewClientID();
	void activateClientThread(std::shared_ptr<GameClientConnection> client);
	bool removeClient(int idToRemove);
	std::shared_ptr<GameClientConnection> getClient(int clientId);
	uint8_t getClientVectorIndex(std::shared_ptr<GameClientConnection> client) const;

	//Receive message and put on a stack
	void receiveMessage(std::shared_ptr<GameClientConnection> client);
	void receiveUdpMessage();

	//Send a message
	//void sendMessageForThread(std::shared_ptr<ServerClient> client);
public:
	//Constructor
	Server();

	//Destructor
	~Server();

	//Run
	void run();

	//Imgui
	void imguiProperties();

	//Is the server live?
	bool isAlive() const;
};