#pragma once

#include "Player.h"
#include "Timer.h"
#include "NetworkUtility.h"

struct EndCondition 
{
	float timeLimit;
	int scoreInBank;
};

struct ServerBank {
	int id;
	int inventory;
	int capacity;
	bool updated;
};

class Game
{
private:
	//Is the game active? false => players are in lobby
	bool m_active;

	TeamColors m_teamColors;

	//List of connected clients. List shared with lobby class.
	std::shared_ptr<std::vector<std::shared_ptr<Player>>> m_players;

	//MineralDrops from dead players
	std::vector<NetShared::PlayerDrop> m_drops;

	//Powerups
	std::vector<NetworkPowerup> m_powerups;
	std::vector<NetworkPowerupBox> m_powerupBox;

	//Banks
	const int m_bankCapacity = 40;
	std::vector<ServerBank> m_banks;

	//Game Timer
	Timer m_timer;
	double m_timeLimit;

	bool m_teams = false;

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

	//Banks
	void addToBank(int bankId, int amount);
	bool bankUpdated();
	std::vector<int> getFullBanks();
	std::vector<ServerBank> getBanks();

	//Active check
	bool isActive() const;

	//Get/Set functions
	float getTimePassed() const;
	float getTimeRemaining() const;
	void setTimeLimit(float t);
	void setTimeRemaining(double t);

	void endGame();

};