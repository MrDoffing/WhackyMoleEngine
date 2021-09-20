#pragma once

#include <iostream>
#include <SFML/Network.hpp>

#include "Lobby.h"


/*
Handles the Networking.
TCP connection with clients.

Has a lobby and initiates the games.
*/

struct Message {
	unsigned int clientIndex;
	sf::Packet packet;
};

class Server
{
private:
	//Socket
	sf::TcpListener m_listenSocket;

	//Is the server live?
	bool m_alive;

	//Pointer to game lobby, handle multiple lobbies in future?
	std::shared_ptr<Lobby> m_lobby;

	//Vector of clients connected to server but no lobby, might be moved
	std::vector<std::shared_ptr<sf::TcpSocket>> m_clients;

	//Vector of received packages
	std::deque<Message> receivedMessages;

	//Handle the incoming package
	void handlePackage(Message);

	//Create lobby

	//Remove lobby

	//Ping, return latency?
	void ping(unsigned int clientIndex);

	std::vector<std::chrono::time_point<std::chrono::high_resolution_clock>> m_pings;

	//Helper function for sending a String to the server
	sf::Socket::Status sendString(std::string str, const unsigned int iClient);

public:
	//Constructor
	Server();

	//Destructor
	~Server();

	//Run
	void run();

	//Accept connection
	bool acceptClient();

	//Send lobbylist
	//bool sendLobbyList(const unsigned int clientIndex);

	//Receive message and put on a stack
	void receiveMessage();

	//Is the server live?
	bool IsAlive() const;
};