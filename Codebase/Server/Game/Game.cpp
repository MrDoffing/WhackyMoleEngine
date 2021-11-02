#include "pch.h"
#include "Game.h"
#include "Mineral.h"

Game::Game(std::shared_ptr<std::vector<std::shared_ptr<Player>>> playerList)
{
	m_active = false;
	m_players = playerList;
	m_timeLimit = 600.0f;

	for (int i = 0; i < 8 * NR_OF_MINERALS_PER_PLAYER; i++)
		m_minerals.push_back(30);
}

Game::~Game()
{

}

void Game::startGame()
{
	m_active = true;
	m_timeLimit = m_endCondition.timeLimit;
	m_timer.reset();

	for (int i = 0; i < m_players->size(); i++)
	{
		m_players->at(i)->clear();
	}
}

void Game::update()
{
	if (m_active)
	{
		m_timer.update();
		m_timeLimit -= (float)m_timer.getDt();
	}
}

bool Game::gameOver()
{
	bool result = false;

	if (m_timeLimit <= 0.0)
	{
		result = true;
	}
	else
	{
		for (int i = 0; i < m_players->size(); i++)
		{
			if (m_players->at(i)->getScoreInBank() >= m_endCondition.scoreInBank)
			{
				result = true;
			}
		}
	}

	return result;
}

void Game::distributeDamage(std::vector<DamageEvent> events)
{
	for (int i = 0; i < events.size(); i++)
	{
		for (int j = 0; j < m_players->size(); j++)
		{
			if (m_players->at(j)->getId() == events.at(i).playerId)
			{
				m_players->at(j)->takeDamage(events.at(i).dmg);
			}
		}
	}
}

void Game::damageMineral(int id, int damage)
{
	m_minerals.at(id) -= damage;
	std::cout << "Dealt " << damage << " to mineral " << id << "\n";
}

void Game::createDrop(DropEvent de)
{
	m_drops.push_back(de);
}

void Game::removeDrop(DropEvent de)
{
	for (int i = 0; i < m_drops.size(); i++)
	{
		if (m_drops.at(i).dropId == de.dropId)
		{
			for (int j = 0; j < m_players->size(); j++)
			{
				if(m_players->at(j)->getId() == de.recieverId)
					m_players->at(j)->addScoreToInventory(m_drops.at(i).score);
			}

			m_drops.erase(m_drops.begin() + i);
			break;
		}
	}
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
	m_timeLimit = 600.0f;
	for (int i = 0; i < m_players->size(); i++)
	{
		m_players->at(i)->clear();
	}
}

void Game::setTimeLimit(float t)
{
	m_endCondition.timeLimit = t;
}

void Game::setTimeRemaining(double t)
{
	m_timeLimit = t;
}
