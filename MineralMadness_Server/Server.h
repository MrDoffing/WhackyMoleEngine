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

	//Sockets
	sf::TcpListener socketListener;
};

class Server
{
private:
	bool m_alive;

	std::shared_ptr<Game> m_game;
	std::shared_ptr<Lobby> m_lobby;
public:
	Server();
	~Server();

	bool IsAlive() const;
};