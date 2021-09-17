#include "pch.h"
#include "Server.h"

Server::Server()
{
	m_alive = true;
}

Server::~Server()
{

}

bool Server::IsAlive() const
{
	return m_alive;
}