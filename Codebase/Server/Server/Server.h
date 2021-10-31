#pragma once
#include "Lobby.h"

#define SERVER_TICK_RATE 60.0

/*
Handles the Networking.
TCP connection with clients.

Has a lobby and initiates the games.
*/

struct Client
{
	std::shared_ptr<sf::TcpSocket> cSocket;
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
	//Socket
	sf::TcpListener m_listenSocket;
	std::shared_ptr<sf::UdpSocket> m_udpSocket;
	std::shared_ptr<std::thread> m_udpThread = nullptr;

	//Is the server live?
	bool m_alive;

	//Start UDP receiver thread
	bool m_udpThreadStarted = false;

	//Pointer to game lobbys
	std::vector<std::shared_ptr<Lobby>> m_lobbys;

	//Vector of clients connected to server but no lobby
	std::vector<std::shared_ptr<Client>> m_clients;

	//The id of the next incoming client (Not foolproof but should hold for a while)
	int nextClientId = 1;

	//Vector of received packages
	std::deque<ClientToServerMessage> m_receivedMessages;

	//Thread that only works with receiving packages
	//std::thread receiverThread;
	std::mutex m_receiveMutex;

	sf::SocketSelector m_udpSelector;

	//Handle the incoming package
	//void handlePackage(PacketWithIndex); //Deprecated
	void handlePackage(ClientToServerMessage);
	void handlePackages();

	//Create lobby
	bool createLobby();

	//Remove lobby
	bool removeLobby(int id);

	//Send lobbylist
	//bool sendLobbyList(const unsigned int clientIndex);

	//Move a client to a lobby
	void joinLobby(std::shared_ptr<Client> client, int lobbyId);

	//Accept connection
	void acceptClient();

	//Receive message and put on a stack
	//void receiveMessages(); //Deprecated
	void receiveMessage(std::shared_ptr<Client> client);
	void receiveUdpMessage();

	void activateClientThread(std::shared_ptr<Client> client);

	//Helper function for sending a String to the server
	//sf::Socket::Status sendString(std::string str, const unsigned int iClient);

	//Helper function to remove a client with a specific clientId
	bool removeClient(int idToRemove);

	std::shared_ptr<Client> getClient(int clientId);

	uint8_t getClientVectorIndex(std::shared_ptr<Client> client) const;

	std::string getLobbyInfoString();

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