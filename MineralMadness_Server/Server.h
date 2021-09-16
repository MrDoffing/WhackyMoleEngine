#pragma once

#include <iostream>
#include <SFML/Network.hpp>

#include "Game.h"
#include "Lobby.h"


/*
Handles the Networking.
TCP connection with clients.

Has a lobby and initiates the games.
*/

struct client
{
	std::string name;
	std::string ipAdress;
	std::string port;
	int clientId;
};

class Server
{
private:
	//Sockets
	sf::TcpListener socketListener;

	bool m_alive;

	std::shared_ptr<Game> m_game;
	std::shared_ptr<Lobby> m_lobby;
public:
	Server();
	~Server();

	void run();

	bool IsAlive() const;
};