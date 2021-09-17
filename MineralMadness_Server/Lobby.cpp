#include "Lobby.h"

Lobby::Lobby()
{

}

Lobby::~Lobby()
{

}

bool Lobby::InitializeGame()
{
	return false;
}

bool Lobby::RestartGame()
{
	return false;
}

bool Lobby::AddPlayer(sf::TcpSocket socket)
{
	//m_lobbyPlayers.push_back(new )
	return false;
}

bool Lobby::RemovePlayer()
{
	return false;
}

void Lobby::receiveMessages()
{
	ThreadPool* tp = ThreadPool::getInstance();
	for (size_t i = 0; i < m_lobbyPlayers.size(); i++)
	{
		tp->queue([this, i] {
			sf::Packet packet;
			packet = GetPlayer(i)->recieveMessage();

			m_packets.push_back(packet);
			});
	}
}

std::shared_ptr<Player> Lobby::GetPlayer(sf::TcpSocket)
{
	return std::shared_ptr<Player>();
}

std::shared_ptr<Player> Lobby::GetPlayer(int id)
{
	return std::shared_ptr<Player>();
}