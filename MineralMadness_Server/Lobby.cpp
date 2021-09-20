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

bool Lobby::AddPlayer(std::shared_ptr<sf::TcpSocket> socket, std::string name)
{
	std::shared_ptr<Player> player(new Player());
	player->SetSocket(socket);

	m_lobbyPlayers->push_back(player);
	return false;
}

bool Lobby::RemovePlayer()
{
	return false;
}

void Lobby::receiveMessages()
{
	ThreadPool* tp = ThreadPool::getInstance();
	for (size_t i = 0; i < m_lobbyPlayers->size(); i++)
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