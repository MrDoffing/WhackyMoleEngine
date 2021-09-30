#include "pch.h"
#include "PlayerClient.h"

PlayerClient::PlayerClient()
{
	
}

PlayerClient::~PlayerClient()
{
}

void PlayerClient::update(double dt)
{
}

std::string PlayerClient::getName()
{
	return m_name;
}

float PlayerClient::getHealth()
{
	return m_health;
}

int PlayerClient::getMinerals()
{
	return m_minerals;
}

void PlayerClient::setName(std::string name)
{
	m_name = name;
}

void PlayerClient::setHealth(float health)
{
	m_health = health;
}

void PlayerClient::addHealth(float health)
{
	m_health += health;
}

void PlayerClient::setMinerals(int nrOfMinerals)
{
	m_minerals = nrOfMinerals;
}

void PlayerClient::addMinerals(int nrOfMinerals)
{
	m_minerals += nrOfMinerals;
}
