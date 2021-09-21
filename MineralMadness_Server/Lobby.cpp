#include "pch.h"
#include "Lobby.h"

Lobby::Lobby(std::string name, int id)
{
	m_lobbyPlayers = std::make_shared<std::vector<std::shared_ptr<Player>>>();
	m_game = std::make_shared<Game>(m_lobbyPlayers);

	m_lobbyName = name;
	m_id = id;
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
	std::shared_ptr<Player> player(new Player(socket, name));

	m_lobbyPlayers->push_back(player);

	return false;
}

bool Lobby::RemovePlayer(std::shared_ptr<sf::TcpSocket> socket)
{
	bool result = false;
	int nrOfPlayers = m_lobbyPlayers->size();

	for (int i = 0; i < nrOfPlayers; i++)
	{
		if (m_lobbyPlayers->at(i)->GetSocket() == socket)
		{
			m_lobbyPlayers->erase(m_lobbyPlayers->begin() + i);
			result = true;
			break;
		}
	}

	return result;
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

std::shared_ptr<Player> Lobby::GetPlayer(std::shared_ptr<sf::TcpSocket> socket) const
{
	std::shared_ptr<Player> player(new Player());
	int nrOfPlayers = m_lobbyPlayers->size();

	for (int i = 0; i < nrOfPlayers; i++)
	{
		if (m_lobbyPlayers->at(i)->GetSocket() == socket)
		{
			player = m_lobbyPlayers->at(i);
			break;
		}
	}

	return player;
}

std::shared_ptr<Player> Lobby::GetPlayer(int id) const
{
	std::shared_ptr<Player> player(new Player());
	int nrOfPlayers = m_lobbyPlayers->size();

	for (int i = 0; i < nrOfPlayers; i++)
	{
		if (m_lobbyPlayers->at(i)->GetId() == id)
		{
			player = m_lobbyPlayers->at(i);
			break;
		}
	}

	return player;
}

int Lobby::GetID() const
{
	return m_id;
}

bool Lobby::ClearPlayerList()
{
	bool result = false;

	if (!m_game->IsActive())
	{
		m_lobbyPlayers->clear();
		result = true;
	}

	return result;
}