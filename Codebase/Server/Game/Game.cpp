#include "pch.h"
#include "Game.h"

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
	m_active = true;
	m_timer.reset();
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
	return false;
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

void Game::setTimeLimit(float t)
{
	m_timeLimit = t;
}