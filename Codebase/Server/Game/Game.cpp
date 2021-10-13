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

void Game::distributeDamage(std::vector<DamageEvent> events)
{
	for (int i = 0; i < events.size(); i++)
	{
		getPlayer(events.at(i).playerId)->takeDamage(events.at(i).dmg);
	}
}

bool Game::isActive() const
{
	return m_active;
}

std::shared_ptr<Player> Game::getPlayer(int id) const
{
	std::shared_ptr<Player> player(new Player());
	size_t nrOfPlayers = m_players->size();

	for (int i = 0; i < nrOfPlayers; i++)
	{
		if (m_players->at(i)->getId() == id)
		{
			player = m_players->at(i);
			break;
		}
	}

	return player;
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