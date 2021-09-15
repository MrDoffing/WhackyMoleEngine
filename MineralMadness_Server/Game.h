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
	Game();
	~Game();
	
	std::shared_ptr<Terrain> m_terrain;
	std::vector<std::shared_ptr<Player>> m_players;
	std::vector<std::shared_ptr<Bomb>> m_bombs;
public:

};