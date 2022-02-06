#pragma once

#include "Player.h"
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

	TeamColors m_teamColors;

	//List of connected clients. List shared with lobby class.
	std::shared_ptr<std::mutex> m_playerMutex;
	std::shared_ptr<std::vector<std::shared_ptr<Player>>> m_players;

	//MineralDrops from dead players
	std::vector<NetShared::PlayerDrop> m_drops;

	//Powerups
	std::vector<NetworkPowerup> m_powerups;
	std::vector<NetworkPowerupBox> m_powerupBox;


	//Game Timer
	Timer m_timer;
	double m_timeLimit;

	bool m_teams = false;

	EndCondition m_endCondition;
public:

	//Constructor
	Game(std::shared_ptr<std::vector<std::shared_ptr<Player>>> playerList, std::shared_ptr<std::mutex> mutex);
	//Destructor
	~Game();

	//Start Game
	void startGame();

	void setWinCondition(int score);

	void resetGame();

	void update();

	void setTeams(bool status);
	bool getTeams() const;

	bool gameOver();

	void createDrop(NetShared::PlayerDrop de);
	void removeDrop(NetShared::PlayerDrop de);
	

	void addPowerUp(NetworkPowerup p);
	bool removePowerup(NetworkPowerup p);
	void addPowerUpBox(NetworkPowerupBox p);
	bool damagePowerupBox(NetworkPowerupBox p);

	//Active check
	bool isActive() const;

	//Get/Set functions
	float getTimePassed() const;
	float getTimeRemaining() const;
	void setTimeLimit(float t);
	void setTimeRemaining(double t);

};