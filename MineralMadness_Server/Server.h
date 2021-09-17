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

	//Todo
	//std::vector<std::shared_ptr<player>> m_players;

	//Handle the incoming package
	void handlePackage(Message);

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


	//Receive message and put on a stack
	void receiveMessage();

	//Is the server live?
	bool IsAlive() const;
};