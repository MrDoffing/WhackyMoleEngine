#include "pch.h"
#include "Lobby.h"
#include "Server.h"

void Lobby::handlePackages()
{
	size_t nrOfPackages = m_csms.size(); //Because we dont want to dynamically increase the length of the loop when new packages come in
	for (size_t i = 0; i < nrOfPackages; i++)
	{
		ClientToServerMessage csm;

		//Get a package
		if (&m_csms.front() != nullptr)
		{
			csm = m_csms.front();
		}
		else
		{
			std::cout << "Warning! Dequeue fron contains nullptr. Popping element." << std::endl;
		}
		
		/*
		std::cout << std::endl << std::endl << std::endl << std::endl;

		std::cout << "Lobby: " << csm.iLobby << std::endl;
		std::cout << "Client id: " << csm.clientId << std::endl;
		std::cout << "Info: " << csm.info << std::endl;
		std::cout << "Chat msg: " << csm.chatMessage.stringMsg << std::endl;
		std::cout << "Time Stamp: " << csm.chatMessage.timeStamp << std::endl;
		for (int i = 0; i < csm.input.size(); i++)
		{
			std::cout << "Input: " << i << ": " << csm.input.at(i) << std::endl;
		}
		std::cout << "Rotation: " << csm.rotation.x << ", " << csm.rotation.y << ", " << csm.rotation.z << std::endl;
		std::cout << "Position: " << csm.position.x << ", " << csm.position.y << ", " << csm.position.z << std::endl;*/


		if (csm.info == 2)
		{
			GetPlayer(csm.clientId)->SetPos(csm.position);
		}
		else if (csm.info == 1)
		{
			//Handle the package, currently only chat messages
			m_chatMessages.push_back(csm.chatMessage);
		}

		std::string tempStr = csm.chatMessage.stringMsg;

		if (tempStr.substr(0, 8) == "/retPing")
		{
			receivePing(csm.clientId);
		}
		else if (tempStr.substr(0, 8) == "/setName" && tempStr.size() > 8)
		{
			std::cout << "Request to change name from client: " << csm.clientId << ". New name: " << tempStr.substr(9, tempStr.size()) << std::endl;
			GetPlayer(csm.clientId)->SetName(tempStr.substr(9, tempStr.size()));
		}


		//Remove the first item in the queue
		m_csms.pop_front();
	}
}

void Lobby::updateGameLogic()
{
	//Not a whole lot to do here right now
	m_chatMessages.sort(compareChatMessage);
}

void Lobby::sendSnapShot()
{
	//"Create the snapshot"
	std::string chatString;
	size_t nrOfMessages = m_chatMessages.size();
	for (size_t i = 0; i < nrOfMessages; i++)
	{
		chatString.append(m_chatMessages.front().stringMsg);
		chatString.append("\n");
		m_chatMessages.pop_front();
	}

	//Send the snapshot to every player
	sf::Packet packet;
	SnapShot ss;
	ss.chatMessage = chatString;

	for (size_t i = 0; i < m_lobbyPlayers->size(); i++)
	{
		PlayerData pd;
		pd.playerId = m_lobbyPlayers->at(i)->GetId();
		pd.positions = m_lobbyPlayers->at(i)->GetPos();
		pd.directions = float3(1, 2, 3);
		pd.playerName = m_lobbyPlayers->at(i)->GetName();
		pd.pingTime = m_lobbyPlayers->at(i)->getPing();
		ss.playerData.push_back(pd);
		ss.nrPlayerData++;
	}

	//Ping clients
	if (m_pingCounter > SERVER_TICK_RATE)
	{
		m_pingCounter = 0;
		ss.ping = true;
		sendPing();
	}
	else
	{
		ss.ping = false;
		m_pingCounter++;
	}

	if (packet << ss)// && chatString.size())
	{
		sf::Socket::Status status;
		for (size_t i = 0; i < m_lobbyPlayers->size(); i++)
		{
			status = m_lobbyPlayers->at(i)->GetSocket()->send(packet);
			switch (status)
			{
			case sf::Socket::Done:
				break;
			case sf::Socket::NotReady:
				break;
			case sf::Socket::Partial:
				break;
			case sf::Socket::Disconnected:
				std::cout << "Number of players before removal: " << m_lobbyPlayers->size() << std::endl;
				m_lobbyPlayers->at(i)->GetSocket()->disconnect();
				m_lobbyPlayers->erase(m_lobbyPlayers->begin() + i);
				std::cout << "Number of players after removal: " << m_lobbyPlayers->size() << std::endl;
				break;
			case sf::Socket::Error:
				break;
			default:
				break;
			}
		}
	}
}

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

bool Lobby::AddPlayer(std::shared_ptr<sf::TcpSocket> socket, std::string name, int id)
{
	std::shared_ptr<Player> player(new Player(socket, name, id));

	player->setPingSendTime(std::chrono::steady_clock::now());
	m_lobbyPlayers->push_back(player);

	return false;
}

bool Lobby::RemovePlayer(std::shared_ptr<sf::TcpSocket> socket)
{
	bool result = false;
	size_t nrOfPlayers = m_lobbyPlayers->size();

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
	/*ThreadPool* tp = ThreadPool::getInstance();
	for (size_t i = 0; i < m_lobbyPlayers->size(); i++)
	{
		tp->queue([this, i] {
			sf::Packet packet;
			packet = GetPlayer(i)->recieveMessage();

			m_packets.push_back(packet);
			});
	}*/
}

void Lobby::pushBackPacket(ClientToServerMessage csm)
{
	m_csms.push_back(csm);
}

void Lobby::run()
{
	//Handle packages
	handlePackages();

	//Update game logic
	updateGameLogic();

	//Send snapshot
	sendSnapShot();
}

std::shared_ptr<Player> Lobby::GetPlayer(std::shared_ptr<sf::TcpSocket> socket) const
{
	std::shared_ptr<Player> player(new Player());
	size_t nrOfPlayers = m_lobbyPlayers->size();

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
	size_t nrOfPlayers = m_lobbyPlayers->size();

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

uint32_t Lobby::GetSeed() const
{
	return m_seed;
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

void Lobby::sendPing()
{
	for (unsigned int i = 0; i < m_lobbyPlayers->size(); i++)
	{
		//Set time of ping sent
		m_lobbyPlayers->at(i)->setPingSendTime(std::chrono::steady_clock::now());
	}
}

void Lobby::receivePing(int clientId)
{
	//Set time of ping return
	std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();

	//Get player who returend ping and set ping time
	std::shared_ptr<Player> player = GetPlayer(clientId);
	std::chrono::duration<double, std::milli> pingTime = now - player->getPingSendTime();
	player->setPing(pingTime.count() / 2.0);

	//Print player ping on server
	std::cout << "Player " << clientId << " has ping " << player->getPing() << "ms\n";
}