#pragma once
#include "Lobby.h"

#define SERVER_TICK_RATE 60.0

struct Client
{
	std::shared_ptr<sf::TcpSocket> m_receiverSocket;
	std::shared_ptr<sf::TcpSocket> m_senderSocket;
	//std::shared_ptr<sf::UdpSocket> cUdpSocket;
	std::string cName = "Player";
	int clientId = NULL;

	std::shared_ptr<std::thread> cThread;
	bool cConnected = false;

	sf::SocketSelector m_selector;
};

class Server
{
private:
	/* Server status */
	bool m_alive;

	/* Vectors */
	std::vector<std::shared_ptr<Lobby>> m_lobbys;
	std::vector<std::shared_ptr<Client>> m_clients;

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
	bool createLobby();
	bool removeLobby(int id);
	void joinLobby(std::shared_ptr<Client> client, int lobbyId);
	void spectateLobby(std::shared_ptr<Client> client, int lobbyId);

	/* Client Functions */
	void acceptClient();
	int createNewClientID();
	void activateClientThread(std::shared_ptr<Client> client);
	bool removeClient(int idToRemove);
	std::shared_ptr<Client> getClient(int clientId);
	uint8_t getClientVectorIndex(std::shared_ptr<Client> client) const;

	//Receive message and put on a stack
	void receiveMessage(std::shared_ptr<Client> client);
	void receiveUdpMessage();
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