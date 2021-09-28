#pragma once
#include "Lobby.h"
#include "Timer.h"

#define SERVER_TICK_RATE 2.0

/*
Handles the Networking.
TCP connection with clients.

Has a lobby and initiates the games.
*/

struct Client 
{
	std::shared_ptr<sf::TcpSocket> cSocket;
	std::string cName = "Player";
	int clientId = NULL;

	std::thread* cThread = nullptr;
	bool cConnected = false;
};

class Server
{
private:
	//Socket
	sf::TcpListener m_listenSocket;

	//Is the server live?
	bool m_alive;

	//Pointer to game lobbys
	std::vector<std::shared_ptr<Lobby>> m_lobbys;

	//Vector of clients connected to server but no lobby
	std::vector<Client> m_clients;

	//The id of the next incoming client (Not foolproof but should hold for a while)
	int nextClientId = 1;

	//Vector of received packages
	std::deque<ClientToServerMessage> m_receivedMessages;

	//Vector of sent pings, multiple becuase one per client TODO move to Lobby
	std::vector<std::chrono::time_point<std::chrono::high_resolution_clock>> m_pings;

	//Thread that only works with receiving packages
	std::thread receiverThread;

	//Timer variables for ping
	Timer m_timer;
	//double m_sendTime = 0.0;
	//double m_pingTime = 0.0;
	std::chrono::time_point<std::chrono::high_resolution_clock> m_sendTime;
	std::chrono::time_point<std::chrono::high_resolution_clock> m_pingTime;

	//Handle the incoming package
	//void handlePackage(PacketWithIndex); //Deprecated
	void handlePackage(ClientToServerMessage); //Deprecated
	void handlePackages();

	//Create lobby
	bool CreateLobby();

	//Remove lobby
	bool RemoveLobby(int id);

	//Send lobbylist
	//bool sendLobbyList(const unsigned int clientIndex);

	//Move a client to a lobby
	void joinLobby(Client, int lobbyId);

	//Ping, return latency?
	void ping(unsigned int clientIndex);

	//Accept connection
	void acceptClient();

	//Receive message and put on a stack
	void receiveMessages();
	void receiveMessage(Client client);

	void activateClientThread(Client client);

	//Helper function for sending a String to the server
	sf::Socket::Status sendString(std::string str, const unsigned int iClient);

	//Helper function to remove a client with a specific clientId
	bool removeClient(int idToRemove);

	Client getClient(int clientId);

	uint8_t getClientVectorIndex(Client client) const;

public:
	//Constructor
	Server();

	//Destructor
	~Server();

	//Run
	void run();
	void sendPing();
	void receivePing();

	//Is the server live?
	bool IsAlive() const;
};

//TODO
// Add seperate infite loop thread for receiving messages