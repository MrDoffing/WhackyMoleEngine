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
	bool m_active;

	std::shared_ptr<Terrain> m_terrain;
	std::shared_ptr<std::vector<std::shared_ptr<Player>>> m_players;
	std::vector<std::shared_ptr<Bomb>> m_bombs;
public:
	Game();
	~Game();

	bool IsActive() const;

};