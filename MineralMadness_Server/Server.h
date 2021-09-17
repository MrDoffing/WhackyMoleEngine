#pragma once

#include <iostream>
#include <SFML/Network.hpp>

#include "Lobby.h"


/*
Handles the Networking.
TCP connection with clients.

Has a lobby and initiates the games.
*/

class Server
{
private:
	//Socket
	sf::TcpListener m_listenSocket;

	//Is the server live?
	bool m_alive;

	//Pointer to game lobby, handle multiple lobbies in future?
	std::shared_ptr<Lobby> m_lobby;

	//Todo
	//std::vector<std::shared_ptr<player>> m_players;
	//std::deque<sf::Packet> receivedMessages;
public:
	//Constructor
	Server();

	//Destructor
	~Server();

	//Run
	void run();

	//Receive message and put on a heap, to be handled by lobby class
	void receiveMessage();

	//Is the server live?
	bool IsAlive() const;
};