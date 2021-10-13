#pragma once

#include "Terrain.h"
#include "Player.h"
#include "Bomb.h"
#include "Timer.h"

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

	//Game Timer
	Timer m_timer;
	double m_timeLimit;
public:
	//Constructor
	Game(std::shared_ptr<std::vector<std::shared_ptr<Player>>> playerList);
	//Destructor
	~Game();

	//Start Game
	void startGame();

	//Game loop
	void update();

	void distributeDamage(std::vector<DamageEvent> events);

	//Active check
	bool isActive() const;

	//Get/Set functions
	std::shared_ptr<Player> getPlayer(int id) const;
	float getTimePassed() const;
	float getTimeRemaining() const;
	void setTimeLimit(float t);

};