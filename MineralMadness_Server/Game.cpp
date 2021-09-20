#include "Game.h"

Game::Game()
{
	m_active = false;
}

Game::~Game()
{

}

bool Game::IsActive() const
{
	return m_active;
}