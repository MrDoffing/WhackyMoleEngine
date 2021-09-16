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
	//Sockets
	sf::TcpListener m_listenSocket;

	bool m_alive;

	std::shared_ptr<Lobby> m_lobby;
public:
	Server();
	~Server();

	void run();

	bool IsAlive() const;
};