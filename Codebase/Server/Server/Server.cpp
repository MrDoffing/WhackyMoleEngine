#include "pch.h"
#include "Server.h"
#include "Profiler.h"

Server::Server()
{
	m_alive = true;

	sf::Socket::Status listeningStatus = m_listenSocket.listen(SERVER_PORT);
	if (listeningStatus != sf::Socket::Done)
	{
		std::cout << "error listening: " << listeningStatus << std::endl;
		m_alive = false;
	}
	m_listenSocket.setBlocking(false); //Threads no longer blocked until finished with task

	m_udpSocket = std::make_shared<sf::UdpSocket>();
	m_udpSocket->setBlocking(true);
	m_udpSocket->bind(SERVER_PORT);

	m_udpSelector.add(*m_udpSocket);

	createLobby();
}

Server::~Server()
{
	m_alive = false;

	m_udpSelector.clear();

	ThreadPool::getInstance()->WaitForAll();
	m_udpThread->join();
	m_udpThread.reset();
	while (m_clients.size() > 0)
	{
		removeClient(m_clients.at(0)->clientId);
	}
	m_listenSocket.close();
	m_udpSocket->unbind();
}

void Server::handlePackageDeque()
{
	size_t nrOfPackages = m_receivedMessages.size();
	for (size_t i = 0; i < nrOfPackages; i++)
	{
		//We know that all messages here are for the server
		handlePackage(m_receivedMessages.front());

		m_receiveMutex.lock();
		m_receivedMessages.pop_front();
		m_receiveMutex.unlock();
	}
}

void Server::handlePackage(ClientToServer::CSM csm)
{
	ClientToServer::packageType type;

	if (csm.packet >> type)
	{
		if (type == ClientToServer::packageType::JoinLobby)
		{
			int id;
			csm.packet >> id;

			std::cout << "Request from client: " << csm.header.clientId << " to join lobby " << id << std::endl;
			std::shared_ptr<Client> clientPtr = getClient(csm.header.clientId);

			if (clientPtr != nullptr)
			{
				std::cout << "Sending client " << csm.header.clientId << " to lobby " << id << std::endl;
				joinLobby(clientPtr, id);
			}
			else
			{
				std::cout << "Error finding client in handlePackage" << std::endl;
			}
		}
		else if (type == ClientToServer::packageType::JoinAsSpectator)
		{
			int id;
			csm.packet >> id;

			std::cout << "Request from client: " << csm.header.clientId << " to spectate lobby " << id << std::endl;
			std::shared_ptr<Client> clientPtr = getClient(csm.header.clientId);

			if (clientPtr != nullptr)
			{
				spectateLobby(clientPtr, id);
			}
			else
			{
				std::cout << "Error finding client in handlePackage" << std::endl;
			}
		}
		else if (type == ClientToServer::packageType::GetLobbyList)
		{
			sf::Packet packet;
			packet << ServerToClient::packageType::LobbyList;

			std::vector<ServerToClient::Lobby> vec;

			for (int i = 0; i < m_lobbys.size(); i++)
			{
				ServerToClient::Lobby temp;
				temp.id = m_lobbys.at(i)->getID();
				temp.name = "Lobby";
				temp.nrPlayer = (int)m_lobbys.at(i)->getNrOfPlayers();
				temp.nrMaxPlayer = 8;
				temp.inLobby = m_lobbys.at(i)->inLobby();

				vec.push_back(temp);
			}

			packet << vec;

			std::shared_ptr<Client> client = getClient(csm.header.clientId);
			if (client != nullptr)
			{
				client->cSocket->send(packet);
			}
		}
		else
		{
			std::cout << "Unhandled package!\n";
		}
	}
}

bool Server::createLobby()
{
	bool result = false;

	int id = -1;
	//Find the lowest lobbyID we can use
	for (int iterId = 0; iterId < 128; iterId++)
	{
		bool exists = false;
		for (int iterLobby = 0; iterLobby < m_lobbys.size(); iterLobby++)
		{
			if (m_lobbys.at(iterLobby)->getID() == iterId)
			{
				exists = true;
			}
		}
		if (!exists)
		{
			id = iterId;
			break;
		}
	}

	if (id != -1)
	{
		std::string lobbyName = "Lobby: " + std::to_string(id); //Give client option to name their own lobby?

		std::shared_ptr<Lobby> lobby(new Lobby(lobbyName, id, m_udpSocket));
		m_lobbys.push_back(lobby);

		result = true;
	}

	return result;
}

bool Server::removeLobby(int id)
{
	bool result = false;
	size_t nrOfLobbies = m_lobbys.size();

	for (int i = 0; i < nrOfLobbies; i++)
	{
		if (m_lobbys.at(i)->getID() == id)
		{
			m_lobbys.erase(m_lobbys.begin() + i);
			result = true;
			break;
		}
	}

	return result;
}

void Server::joinLobby(std::shared_ptr<Client> client, int lobbyId)
{
	//Find the lobby
	size_t iLobby = -1;
	for (size_t i = 0; i < m_lobbys.size(); i++)
	{
		if (m_lobbys.at(i)->getID() == lobbyId)
		{
			//Check if lobby is joinable
			if (m_lobbys.at(i)->joinable())
			{
				//Transfer ownership of pointer
				m_lobbys.at(i)->addPlayer(client->cSocket, client->cName, client->clientId);

				//Output info
				std::cout << client->cName << " (" << client->clientId << ") " << "has been transfered to lobby " << lobbyId << std::endl;

				sf::Packet packet;
				packet << ServerToClient::packageType::LobbyId;
				packet << lobbyId;
				getClient(client->clientId)->cSocket->send(packet);
				break;
			}
		}
	}
}

void Server::spectateLobby(std::shared_ptr<Client> client, int lobbyId)
{
	//Find the lobby
	size_t iLobby = -1;
	for (size_t i = 0; i < m_lobbys.size(); i++)
	{
		if (m_lobbys.at(i)->getID() == lobbyId)
		{
			//Transfer ownership of pointer
			m_lobbys.at(i)->addSpectator(client->cSocket, client->clientId);

			//Output info
			std::cout << client->cName << " (" << client->clientId << ") " << "has started spectating lobby " << lobbyId << std::endl;

			sf::Packet packet;
			packet << ServerToClient::packageType::SpectateLobby;
			packet << lobbyId;
			packet << m_lobbys.at(i)->getLobbySettings();
			getClient(client->clientId)->cSocket->send(packet);
			break;
		}
	}
}

bool Server::removeClient(int idToRemove)
{
	bool removed = false;

	for (size_t j = 0; j < m_lobbys.size(); j++)
	{
		if (m_lobbys.at(j)->removePlayer(idToRemove))
			std::cout << "Player " << idToRemove << " removed!" << std::endl;
		else if (m_lobbys.at(j)->removeSpectator(idToRemove))
			std::cout << "Spectator " << idToRemove << " removed!" << std::endl;
	}

	for (size_t i = 0; i < m_clients.size(); i++)
	{
		if (m_clients.at(i)->clientId == idToRemove)
		{
			m_clients.at(i)->cConnected = false;
			m_clients.at(i)->cThread->join();
			m_clients.at(i)->cThread.reset();
			m_clients.at(i)->m_selector.remove(*m_clients.at(i)->cSocket);
			m_clients.at(i)->m_selector.clear();
			m_clients.at(i)->cSocket->disconnect();
			m_clients.at(i).reset();
			m_clients.erase(m_clients.begin() + i);
			removed = true;
			std::cout << "Client " << idToRemove << " removed!" << std::endl;
			break;
		}
	}

	return removed;
}

std::shared_ptr<Client> Server::getClient(int clientId)
{
	for (size_t i = 0; i < m_clients.size(); i++)
	{
		if (m_clients.at(i)->clientId == clientId)
		{
			return m_clients.at(i);
		}
	}
	return nullptr;
}

uint8_t Server::getClientVectorIndex(std::shared_ptr<Client> client) const
{
	for (uint8_t i = 0; i < m_clients.size(); i++)
	{
		if (m_clients.at(i)->clientId == client->clientId)
		{
			return i;
		}
	}
	return NULL;
}

void Server::run()
{
	//Accept an incoming client if any
	Profiler::start("acceptClient");
	acceptClient();
	Profiler::stop();

	//Handle all packages received so far
	Profiler::start("handlePackages");
	handlePackageDeque();
	Profiler::stop();

	Profiler::start("lobby->run");
	//Run updates for the lobbies, should be one thread per lobby
	for (size_t i = 0; i < m_lobbys.size(); i++)
	{
		m_lobbys.at(i)->run();
	}
	Profiler::stop();

	Profiler::start("clearing disconnected clients");
	for (size_t i = 0; i < m_clients.size(); i++)
	{
		if (!m_clients.at(i)->cConnected)
			removeClient(m_clients.at(i)->clientId);

	}
	Profiler::stop();

	Profiler::start("imguiProperties");
	imguiProperties();
	Profiler::stop();

	//Start UDP thread
	if (!m_udpThreadStarted)
	{
		m_udpThread = std::make_shared<std::thread>(&Server::receiveUdpMessage, this);
		m_udpThreadStarted = true;
	}
}

void Server::imguiProperties()
{
	std::string lobbyName;
	std::string lobbyInfo;
	if (ImGui::Begin("Lobbies"/*, NULL, ImGuiWindowFlags_None*/))
	{
		for (size_t i = 0; i < m_lobbys.size(); i++)
		{
			lobbyName = "Lobby: " + std::to_string(m_lobbys.at(i)->getID());
			ImGui::BulletText(lobbyName.c_str());
			lobbyInfo = "Players: " + std::to_string(m_lobbys.at(i)->getNrOfPlayers());
			if (!m_lobbys.at(i)->inLobby())
				lobbyInfo.append(" - In Game");
			else
				lobbyInfo.append(" - In Lobby");

			ImGui::Indent(15.0f);
			ImGui::BulletText(lobbyInfo.c_str());
			int nrShards = 0;
			for (int j = 0; j < m_lobbys.at(i)->getNrOfPlayers(); j++)
			{
				nrShards += (int)m_lobbys.at(i)->m_lobbyPlayers->at(j)->m_mineralShards.size();
			}
			std::string temp = "m_mineralShards: " + std::to_string(nrShards);
			ImGui::BulletText(temp.c_str());
			int nrBombs = 0;
			for (int j = 0; j < m_lobbys.at(i)->getNrOfPlayers(); j++)
			{
				nrBombs += (int)m_lobbys.at(i)->m_lobbyPlayers->at(j)->getBombs()->size();
			}
			temp = "m_bombs: " + std::to_string(nrBombs);
			ImGui::BulletText(temp.c_str());
			temp = "m_powerUpEventQueue: " + std::to_string(m_lobbys.at(i)->m_powerUpEventQueue.size());
			ImGui::BulletText(temp.c_str());
			temp = "m_powerUpBoxEventQueue: " + std::to_string(m_lobbys.at(i)->m_powerUpBoxEventQueue.size());
			ImGui::BulletText(temp.c_str());
			temp = "m_animationQueue: " + std::to_string(m_lobbys.at(i)->m_animationQueue.size());
			ImGui::BulletText(temp.c_str());
			temp = "m_dropQueue: " + std::to_string(m_lobbys.at(i)->m_dropQueue.size());
			ImGui::BulletText(temp.c_str());
			temp = "m_mineralDrops: " + std::to_string(m_lobbys.at(i)->m_mineralDrops.size());
			ImGui::BulletText(temp.c_str());
			temp = "m_killfeedQueue: " + std::to_string(m_lobbys.at(i)->m_killfeedQueue.size());
			ImGui::BulletText(temp.c_str());
			temp = "m_explosionQueue: " + std::to_string(m_lobbys.at(i)->m_explosionQueue.size());
			ImGui::BulletText(temp.c_str());
			if (ImGui::Button("Kill"))
			{
				m_lobbys.at(i)->endGame();
			}
			ImGui::Unindent(15.0f);
		}
		if (ImGui::Button("Create new lobby"))
		{
			createLobby();
		}
	}
	ImGui::End();
}

void Server::acceptClient()
{
	ThreadPool::getInstance()->queue([this]
		{
			std::shared_ptr<sf::TcpSocket> cSocket = std::make_shared<sf::TcpSocket>();
			sf::Socket::Status acceptingStatus = m_listenSocket.accept(*cSocket);
			bool succeeded = false;
			std::shared_ptr<Client> client = std::make_shared<Client>();

			sf::Packet packet;
			switch (acceptingStatus)
			{
			case sf::Socket::Done:
				client->cSocket = cSocket;
				client->clientId = createNewClientID();
				client->cConnected = true;

				//Add the client to our list of clients
				m_clients.push_back(client);

				//Send the new id to the client
				packet << ServerToClient::packageType::ClientId;
				packet << client->clientId;
				client->cSocket->send(packet);

				//Output
				std::cout << client->cName << "(" << client->clientId << ")" << " connected to server" << std::endl;

				activateClientThread(client);
				break;
			case sf::Socket::Partial:
				std::cout << "error partial connecting to client" << std::endl;
				break;
			case sf::Socket::Disconnected:
				std::cout << "error disconnected while connecting to client" << std::endl;
				cSocket->disconnect();
				break;
			case sf::Socket::Error:
				std::cout << "error connecting to client" << std::endl;
				break;
			case sf::Socket::NotReady: //Default result when noone is connected
				break;
			default:
				std::cout << "Unhandled connection error at acceptClient()" << std::endl;
				break;
			}
		});
}

void Server::receiveMessage(std::shared_ptr<Client> client)
{
	std::cout << "Hello I am a thread and I am receiving packages at clientId " << client->clientId << std::endl;
	while (client->cConnected)
	{
		//Receive the packet
		sf::Packet incomingPacket;

		//ClientToServerMessage csm;
		ClientToServer::CSM csm;

		if (client->m_selector.wait(sf::seconds(0.1f)))
		{
			sf::Socket::Status status = client->cSocket->receive(incomingPacket);

			switch (status)
			{
			case sf::Socket::Done:
				incomingPacket >> csm.header;
				csm.packet = incomingPacket;

				if (csm.header.lobbyId == UINT8_MAX)
				{
					m_receiveMutex.lock();
					m_receivedMessages.push_back(csm); //Should be atomic and be support during MT
					m_receiveMutex.unlock();
				}
				else
				{
					for (size_t i = 0; i < m_lobbys.size(); i++)
					{
						if (m_lobbys.at(i)->getID() == csm.header.lobbyId)
						{
							m_lobbys.at(i)->pushBackPacket(csm);
							break;
						}
					}
				}
				break;
			case sf::Socket::NotReady:
				//std::cout << "Error receiving packet from " << client->clientId << "not ready" << std::endl;
				break;
			case sf::Socket::Partial:
				std::cout << "Error receiving packet from " << client->clientId << "Partial" << std::endl;
				break;
			case sf::Socket::Disconnected:
				std::cout << "Client " << client->clientId << " disconnected" << std::endl;
				client->cConnected = false;
				break;
			case sf::Socket::Error:
				std::cout << "Error receiving packet from " << client->clientId << "Error" << std::endl;
				break;
			default:
				std::cout << "Error receiving packet from " << client->clientId << "Unhandled" << std::endl;
				break;
			}
		}
	}
}

int Server::createNewClientID()
{
	int clientID = 0;
	bool found = true;
	while (found)
	{
		found = false;
		clientID++;
		for (size_t i = 0; i < m_clients.size(); i++)
		{
			if (m_clients.at(i)->clientId == clientID)
			{
				found = true;
				break;
			}
			
		}
	}
	return clientID;
}

void Server::receiveUdpMessage()
{
	while (m_alive)
	{
		if (m_udpSelector.wait(sf::seconds(0.1f)))
		{
			//Varibles used for receiving packet
			sf::Packet incomingPacket;
			ClientInformation clientInfo;
			sf::IpAddress sender;
			unsigned short port;

			//Receive packet. Sender and port are IP and port from packet source
			sf::Socket::Status status = m_udpSocket->receive(incomingPacket, sender, port);

			switch (status)
			{
			case sf::Socket::Done:
				incomingPacket >> clientInfo;

				if (clientInfo.lobbyIndex != UINT8_MAX)
				{
					for (size_t i = 0; i < m_lobbys.size(); i++)
					{
						if (m_lobbys.at(i)->getID() == clientInfo.lobbyIndex)
						{
							std::shared_ptr<Player> player = m_lobbys.at(i)->getPlayer(clientInfo.clientId);
							player->setPos(clientInfo.position);
							player->setRot(clientInfo.rotation);
							player->setIpAndPort(sender, port);
							player->startGrapple(clientInfo.gd.startGrapple, clientInfo.gd.grapplePos, clientInfo.gd.grappleDir);
							player->stopGrapple(clientInfo.gd.stopGrapple);

							std::shared_ptr<Spectator> spectator = m_lobbys.at(i)->getSpectator(clientInfo.clientId);
							spectator->m_ip = sender;
							spectator->m_port = port;
							break;
						}
					}
				}

				break;
			case sf::Socket::NotReady:
				std::cout << "Error receiving UDP packet : Not ready" << std::endl;
				break;
			case sf::Socket::Partial:
				std::cout << "Error receiving UDP packet : Partial" << std::endl;
				break;
			case sf::Socket::Disconnected:
				std::cout << "Error receiving UDP packet : Disconnected" << std::endl;
				break;
			case sf::Socket::Error:
				std::cout << "Error receiving UDP packet : Error" << std::endl;
				break;
			default:
				std::cout << "Error receiving UDP packet : Unhandled" << std::endl;
				break;
			}
		}


	}
}

void Server::activateClientThread(std::shared_ptr<Client> client)
{
	client->m_selector.add(*client->cSocket);
	client->cThread = std::make_shared<std::thread>(&Server::receiveMessage, this, client);
}

bool Server::isAlive() const
{
	return m_alive;
}