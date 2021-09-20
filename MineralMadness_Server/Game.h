#pragma once

#include <iostream>
#include <vector>

#include "Terrain.h"
#include "Player.h"
#include "Bomb.h"


/*
Game loop.

Puts together "snapshots" of the game-state that is sent back to the clients.
These snapshots are made up of everything that has changes since last snapshot.

*/

class Game
{
private:
	//Is the game active? false => players are in lobby
	bool m_active;

	//Terrain
	std::shared_ptr<Terrain> m_terrain;

	//List of connected clients. List shared with lobby class.
	std::shared_ptr<std::vector<std::shared_ptr<Player>>> m_players;

	//List of active bombs in the game.
	std::vector<std::shared_ptr<Bomb>> m_bombs;
public:
	//Constructor
	Game();
	Game(std::shared_ptr<std::vector<std::shared_ptr<Player>>> playerList);
	//Destructor
	~Game();

	//Active check
	bool IsActive() const;

};