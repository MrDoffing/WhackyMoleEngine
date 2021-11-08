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

void Server::handlePackage(sf::Packet packet)
{
	ClientToServer::Header header;


	/*
	std::string tempStr;
	tempStr = csm.chatMessage.stringMsg;

	size_t location = 0;
	size_t prevLoc = 0;
	size_t msgSize = tempStr.size();

	location = tempStr.find("\n", location + 1);
	if (location > tempStr.size())
	{
		location = tempStr.size();
	}
	while (location <= msgSize)
	{
		//Get the string
		tempStr = csm.chatMessage.stringMsg.substr(prevLoc, location);
		prevLoc = location;

		//"Parse" the string
		if (tempStr.substr(0, 5) == "/join" && tempStr.size() > 5)
		{
			std::cout << "Request from client: " << csm.clientId << " to join lobby " << tempStr.substr(6, tempStr.size() - 6) << std::endl;
			std::string lobbyNrStr = tempStr.substr(6, tempStr.size() - 6);
			int iLobby = std::stoi(lobbyNrStr);

			std::cout << "Sending client " << csm.clientId << " to lobby " << iLobby << std::endl;

			std::shared_ptr<Client> clientPtr = getClient(csm.clientId);

			if (clientPtr != nullptr)
			{
				joinLobby(clientPtr, iLobby);
			}
			else
			{
				std::cout << "Error finding client in handlePackage" << std::endl;
			}
		}
		else if (tempStr.substr(0, 13) == "/getLobbyList")
		{
			std::string clientInfo = "Client ID: ";
			clientInfo.append(std::to_string(csm.clientId) + '\n');
			clientInfo.append(getLobbyInfoString());

			sf::Packet packet;

			SnapShot ss;
			ss.chatMessage = clientInfo;
			packet << ss;

			std::shared_ptr<Client> client = getClient(csm.clientId);
			if (client != nullptr)
			{
				client->cSocket->send(packet);
			}
		}
		else if (tempStr != "")
		{
			std::cout << "Unhandled package with string: " << tempStr << std::endl;
		}
		location = tempStr.find("\n", location + 1);
	}
	*/
	
}

void Server::handlePackages()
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

				//Inform client of the transfer
				std::string iLobbyStr = "Lobby ID: " + std::to_string(lobbyId);

				sendString(iLobbyStr, getClient(client->clientId)->cSocket);
				break;
			}
		}
	}
}

bool Server::removeClient(int idToRemove)
{
	bool removed = false;

	for (size_t j = 0; j < m_lobbys.size(); j++)
	{
		if (m_lobbys.at(j)->removePlayer(idToRemove))
		{
			std::cout << "Player " << idToRemove << " removed!" << std::endl;
		}
	}

	for (size_t i = 0; i < m_clients.size(); i++)
	{
		if (m_clients.at(i)->clientId == idToRemove)
		{
			m_clients.at(i)->cConnected = false;
			//std::cout << m_clients.at(i)->cThread.use_count() << std::endl;
			m_clients.at(i)->cThread->join();
			m_clients.at(i)->cThread.reset();
			m_clients.at(i)->m_selector.remove(*m_clients.at(i)->cSocket);
			m_clients.at(i)->m_selector.clear();
			m_clients.at(i)->cSocket->disconnect();


			//std::cout << "Before: " << m_clients.at(i).use_count() << std::endl;
			m_clients.at(i).reset();
			//std::cout << "After: " << m_clients.at(i).use_count() << std::endl;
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

std::string Server::getLobbyInfoString()
{
	std::string lobbyInfo;
	for (size_t i = 0; i < m_lobbys.size(); i++)
	{
		lobbyInfo.append("Lobby " + std::to_string(m_lobbys.at(i)->getID()) + "\n");

		lobbyInfo.append("Players " + std::to_string(m_lobbys.at(i)->getNrOfPlayers()) + '\n');

		if (m_lobbys.at(i)->inLobby())
		{
			lobbyInfo.append("In lobby\n");
		}
		else
		{
			lobbyInfo.append("In match\n");
		}
	}
	return lobbyInfo;
}

void Server::run()
{
	
	//Accept an incoming client if any
	Profiler::start("acceptClient");
	acceptClient();
	Profiler::stop();

	//Handle all packages received so far
	Profiler::start("handlePackages");
	handlePackages();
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

			std::string clientInfo = "Client ID: ";

			SnapShot ss;
			sf::Packet packet;
			switch (acceptingStatus)
			{
			case sf::Socket::Done:
				client->cSocket = cSocket;

				//client.cSocket->setBlocking(false); //UGLY FIX

				client->clientId = nextClientId++;
				client->cConnected = true;

				//Add the client to our list of clients
				m_clients.push_back(client);
				//m_pings.push_back(std::chrono::time_point<std::chrono::high_resolution_clock>());


				//Send the client Id to the client, is there a better way to know who is sending it?
				clientInfo.append(std::to_string(client->clientId) + '\n');
				clientInfo.append(getLobbyInfoString());
				ss.chatMessage = clientInfo;
				packet << ss;
				client->cSocket->send(packet);

				//Output
				std::cout << client->cName << "(" << client->clientId << ")" << " connected to server" << std::endl;

				activateClientThread(client);

				break;
			case sf::Socket::NotReady:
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

		if (client->m_selector.wait(sf::seconds(0.1f)))
		{
			sf::Socket::Status status = client->cSocket->receive(incomingPacket);

			switch (status)
			{
			case sf::Socket::Done:
				//std::cout << "Received packet!" << std::endl;
				//Peek and push to correct lobby
				//incomingPacket >> csm;

				ClientToServer::Header header;
				incomingPacket >> header;

				if (header.lobbyId == UINT8_MAX)
				{
					m_receiveMutex.lock();
					m_receivedMessages.push_back(incomingPacket); //Should be atomic and be support during MT
					m_receiveMutex.unlock();
				}
				else
				{
					for (size_t i = 0; i < m_lobbys.size(); i++)
					{
						if (m_lobbys.at(i)->getID() == header.lobbyId)
						{
							m_lobbys.at(i)->pushBackPacket(incomingPacket);
							break;
						}
					}
				}

				
				

				/*
				* if (csm.iLobby == UINT8_MAX)
				{
					m_receiveMutex.lock();
					m_receivedMessages.push_back(csm); //Should be atomic and be support during MT
					m_receiveMutex.unlock();
				}
				else
				{
					for (size_t i = 0; i < m_lobbys.size(); i++)
					{
						if (m_lobbys.at(i)->getID() == csm.iLobby)
						{
							m_lobbys.at(i)->pushBackPacket(csm);
							break;
						}
					}
				}
				*/
				
				break;
			case sf::Socket::NotReady:
				std::cout << "Error receiving packet from " << client->clientId << "not ready" << std::endl;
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
				//std::cout << "Received packet!" << std::endl;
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