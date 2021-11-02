#pragma once

#include "Terrain.h"
#include "Player.h"
#include "Bomb.h"
#include "Timer.h"
#include "NetworkUtility.h"

struct EndCondition 
{
	float timeLimit;
	int scoreInBank;
};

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

	std::vector<DropEvent> m_drops;

	//List of health for minerals in game.
	std::vector<int> m_minerals;

	//Game Timer
	Timer m_timer;
	double m_timeLimit;

	EndCondition m_endCondition;
public:

	//Constructor
	Game(std::shared_ptr<std::vector<std::shared_ptr<Player>>> playerList);
	//Destructor
	~Game();

	//Start Game
	void startGame();

	void setWinCondition(int score);

	void resetGame();

	//Game loop
	void update();

	bool gameOver();

	void distributeDamage(std::vector<DamageEvent> events);

	void damageMineral(int id, int damage);

	void createDrop(DropEvent de);
	void removeDrop(DropEvent de);

	//Active check
	bool isActive() const;

	//Get/Set functions
	float getTimePassed() const;
	float getTimeRemaining() const;
	void setTimeLimit(float t);
	void setTimeRemaining(double t);

};