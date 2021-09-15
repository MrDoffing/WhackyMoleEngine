#pragma once

#include <iostream>

#include "Game.h"
#include "Lobby.h"


/*
Handles the Networking.
TCP connection with clients.

Has a lobby and initiates the games.
*/

class Server
{
private:
	Server();
	~Server();

	std::shared_ptr<Game> m_game;
	std::shared_ptr<Lobby> m_lobby;
public:

};