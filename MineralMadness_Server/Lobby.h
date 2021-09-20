#pragma once
#include <SFML/Network.hpp>
#include "ThreadPool.h"
#include "Game.h"

class Lobby
{

	/*
	Stores connected clients and performs a ready check before stating the game.
	*/


private:

	std::shared_ptr<std::vector<std::shared_ptr<Player>>> m_lobbyPlayers;

	std::shared_ptr<Game> m_game;
	
	std::deque<sf::Packet> m_packets;

public:
	Lobby();
	~Lobby();

	bool InitializeGame();
	bool RestartGame();
	bool ClearPlayerList();

	bool AddPlayer(std::shared_ptr<sf::TcpSocket> socket, std::string name);
	bool RemovePlayer(std::shared_ptr<sf::TcpSocket> socket);

	void receiveMessages();

	std::shared_ptr<Player> GetPlayer(std::shared_ptr<sf::TcpSocket>) const;
	std::shared_ptr<Player> GetPlayer(int id) const;

	
};
