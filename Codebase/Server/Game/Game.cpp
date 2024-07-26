#include "pch.h"
#include "Game.h"
#include "Mineral.h"

Game::Game(std::shared_ptr<std::vector<std::shared_ptr<Player>>> playerList)
{
	m_active = false;
	m_players = playerList;
	m_timeLimit = 600.0f;
}

Game::~Game()
{

}

void Game::startGame()
{
	resetGame();
	m_active = true;
	m_timeLimit = m_endCondition.timeLimit;
	m_timer.reset();
}

void Game::update()
{
	if (m_active)
	{
		m_timer.update();
		m_timeLimit -= (float)m_timer.getDt();

		for (int i = 0; i < m_banks.size(); i++)
			m_banks.at(i).updated = false;
	}
}

void Game::setTeams(bool status)
{
	m_teams = status;

	for (int i = 0; i < m_players->size(); i++)
	{
		if (m_teams)
		{
			if (i % 2 == 0)
				m_players->at(i)->setColor(m_teamColors.red);
			else
				m_players->at(i)->setColor(m_teamColors.blue);
		}
		else
		{
			m_players->at(i)->setColor(m_teamColors.m_colorList[i % 8]);
		}
	}
}

bool Game::getTeams() const
{
	return m_teams;
}

bool Game::gameOver()
{
	bool result = false;

	if (!m_active)
		return false;

	if (m_timeLimit <= 0.0)
	{
		result = true;
	}
	else
	{
		int teamScore[8] = {0};

		for (int i = 0; i < m_players->size(); i++)
		{
			if (m_teams)
			{
				for (int team = 0; team < 8; team++)
				{
					if (m_players->at(i)->getColor() == m_teamColors.m_colorList[team])
						teamScore[team] += m_players->at(i)->getScoreInBank();

					if (teamScore[team] >= m_endCondition.scoreInBank)
						result = true;
				}
			}
			else if (m_players->at(i)->getScoreInBank() >= m_endCondition.scoreInBank)
				result = true;
		}
	}

	return result;
}

void Game::createDrop(NetShared::PlayerDrop de)
{
	m_drops.push_back(de);
}

void Game::removeDrop(NetShared::PlayerDrop de)
{
	for (int i = 0; i < m_drops.size(); i++)
	{
		if (m_drops.at(i).dropId == de.dropId)
		{
			for (int j = 0; j < m_players->size(); j++)
			{
				if(m_players->at(j)->getClient()->getClientId() == de.recieverId)
					m_players->at(j)->addScoreToInventory(m_drops.at(i).score);
			}
			m_drops.erase(m_drops.begin() + i);
			break;
		}
	}
}

void Game::addPowerUp(NetworkPowerup p)
{
	m_powerups.push_back(p);
}

bool Game::removePowerup(NetworkPowerup p)
{
	bool res = false;
	for (int i = 0; i < m_powerups.size(); i++)
	{
		if (m_powerups.at(i).networkId == p.networkId)
		{
			m_powerups.erase(m_powerups.begin() + i);
			res = true;
			break;
		}
	}
	return res;
}

void Game::addPowerUpBox(NetworkPowerupBox p)
{
	m_powerupBox.push_back(p);
}

bool Game::damagePowerupBox(NetworkPowerupBox p)
{
	bool destroyed = false;
	for (int i = 0; i < m_powerupBox.size(); i++)
	{
		if (m_powerupBox.at(i).networkId == p.networkId)
		{
			m_powerupBox.at(i).health -= p.dmg;
			if (m_powerupBox.at(i).health <= 0)
			{
				m_powerupBox.erase(m_powerupBox.begin() + i);
				destroyed = true;
			}
			break;
		}
	}

	return destroyed;
}

void Game::addToBank(int bankId, int amount)
{
	bool foundBank = false;
	for (int i = 0; i < m_banks.size(); i++)
	{
		if (m_banks.at(i).id == bankId)
		{
			foundBank = true;
			m_banks.at(i).inventory += amount;
			m_banks.at(i).updated = true;
		}
	}

	if (!foundBank)
	{
		ServerBank d;
		d.id = bankId;
		d.inventory = amount;
		d.capacity = m_bankCapacity;
		d.updated = true;
		m_banks.push_back(d);
	}
}

std::vector<int> Game::getFullBanks()
{
	std::vector<int> fullBanks;
	
	for (int i = 0; i < m_banks.size(); i++)
	{
		if (m_banks.at(i).inventory >= m_bankCapacity)
		{
			fullBanks.push_back(m_banks.at(i).id);
			m_banks.at(i).inventory = 0;
		}
	}
	return fullBanks;
}

bool Game::bankUpdated()
{
	bool bankUpdated = false;
	for (int i = 0; i < m_banks.size(); i++)
	{
		if (m_banks.at(i).updated)
			bankUpdated = true;
	}
	return bankUpdated;
}

std::vector<ServerBank> Game::getBanks()
{
	return m_banks;
}

bool Game::isActive() const
{
	return m_active;
}

float Game::getTimePassed() const
{
	return (float)m_timer.getTimePassed();
}

float Game::getTimeRemaining() const
{
	return (float)m_timeLimit;
}

void Game::setWinCondition(int score)
{
	m_endCondition.scoreInBank = score;
}

void Game::resetGame()
{
	m_active = false;
	m_timeLimit = m_endCondition.timeLimit;
	for (int i = 0; i < m_players->size(); i++)
	{
		m_players->at(i)->clear();
	}
	m_banks.clear();
}

void Game::setTimeLimit(float t)
{
	m_endCondition.timeLimit = t;
}

void Game::setTimeRemaining(double t)
{
	m_timeLimit = t;
}

void Game::endGame()
{
	m_active = false;
	m_timeLimit = m_endCondition.timeLimit;

}
