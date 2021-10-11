#include "pch.h"
#include "Game.h"

Game::Game()
{
	m_active = false;
}

Game::Game(std::shared_ptr<std::vector<std::shared_ptr<Player>>> playerList)
{
	m_players = playerList;
}

Game::~Game()
{

}

bool Game::isActive() const
{
	return m_active;
}

float Game::GetTimePassed() const
{
	return (float)m_timer.getTimePassed();
}