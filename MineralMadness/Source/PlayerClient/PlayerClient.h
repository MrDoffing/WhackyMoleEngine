#pragma once
#include "../GameObject/GameObject.h"

class PlayerClient : public GameObject
{
private:
	std::string m_name;
	float m_health;
	int m_minerals;

public: 
	PlayerClient();
	~PlayerClient();

	void update(double dt);
	std::string getName();
	float getHealth();
	int getMinerals();


	void setName(std::string name);
	void setHealth(float health);
	void addHealth(float health);
	void setMinerals(int nrOfMinerals);
	void addMinerals(int nrOfMinerals);

	

	




};