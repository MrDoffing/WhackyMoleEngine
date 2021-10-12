#include "pch.h"
#include "Server.h"

void Server::handlePackage(ClientToServerMessage csm)
{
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
			std::cout << "Request from client: " << csm.clientId << " to join lobby " << tempStr.substr(6, tempStr.size()) << std::endl;
			std::string lobbyNrStr = tempStr.substr(6, tempStr.size());
			int iLobby = std::stoi(lobbyNrStr);

			Client* clientPtr = getClient(csm.clientId);

			if (clientPtr != nullptr)
			{
				joinLobby(*clientPtr, iLobby);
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

			Client* client = getClient(csm.clientId);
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
}

void Server::handlePackages()
{
	size_t nrOfPackages = m_receivedMessages.size();
	for (size_t i = 0; i < nrOfPackages; i++)
	{
		//We know that all messages here are for the server
		handlePackage(m_receivedMessages.front());

		m_receivedMessages.pop_front();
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

void Server::joinLobby(Client client, int lobbyId)
{
	//Find the lobby
	size_t iLobby = -1;
	for (size_t i = 0; i < m_lobbys.size(); i++)
	{
		if (m_lobbys.at(i)->getID() == lobbyId)
		{
			//Transfer ownership of pointer
			m_lobbys.at(i)->addPlayer(client.cSocket, client.cName, client.clientId);

			//Output info
			std::cout << client.cName << " (" << client.clientId << ") " << "has been transfered to lobby " << lobbyId << std::endl;

			//Inform client of the transfer
			std::string iLobbyStr = "Lobby ID: " + std::to_string(lobbyId) + "\nSeed: " + std::to_string(m_lobbys.at(i)->getSeed());
			sendString(iLobbyStr, client.clientId);

			//Remove client from server's lists, No we are keeping the client for the server as well! Thats why its a shared pointer silly!
			/*if (!removeClient(client.clientId))
			{
				std::cout << "Error removing client: " << client.clientId << std::endl;
			}*/

			break;
		}
	}
}

sf::Socket::Status Server::sendString(std::string str, const unsigned int iClient)
{
	SnapShot ss;
	sf::Packet packet;
	sf::Socket::Status status = sf::Socket::Status::Error;
	Client* clientPtr = getClient(iClient);

	if (clientPtr != nullptr)
	{
		ss.chatMessage = str.c_str();
		packet << ss;

		status = clientPtr->cSocket->send(packet);
	}
	else
	{
		std::cout << "Error finding client in sendString()" << std::endl;
	}

	if (status != sf::Socket::Status::Done)
	{
		std::cout << "Failed sending packet." << std::endl;
	}
	return status;
}

bool Server::removeClient(int idToRemove)
{
	bool removed = false;

	for (size_t i = 0; i < m_clients.size(); i++)
	{
		if (m_clients.at(i).clientId == idToRemove)
		{
			m_clients.erase(m_clients.begin() + i);
			removed = true;
			break;
		}
	}

	for (size_t j = 0; j < m_lobbys.size(); j++)
	{
		m_lobbys.at(j)->removePlayer(idToRemove);
	}

	return removed;
}

Client* Server::getClient(int clientId)
{
	for (size_t i = 0; i < m_clients.size(); i++)
	{
		if (m_clients.at(i).clientId == clientId)
		{
			return &m_clients.at(i);
		}
	}
	return nullptr;
}

uint8_t Server::getClientVectorIndex(Client client) const
{
	for (uint8_t i = 0; i < m_clients.size(); i++)
	{
		if (m_clients.at(i).clientId == client.clientId)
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
		lobbyInfo.append("Lobby " + std::to_string(m_lobbys.at(i)->getID()) + '\n');
		lobbyInfo.append("Players " + std::to_string(m_lobbys.at(i)->getNrOfPlayers()) + '\n');
	}
	return lobbyInfo;
}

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
	

	//receiverThread = std::thread(&Server::receiveMessages, this);

	createLobby();
}

Server::~Server()
{
	m_alive = false;
	ThreadPool::getInstance()->WaitForAll();
	for (size_t i = 0; i < m_clients.size(); i++)
	{
		m_clients.at(i).cSocket->disconnect();
	}
	m_listenSocket.close();
}

void Server::run()
{

	//Accept an incoming client if any
	acceptClient();

	//Handle all packages received so far
	handlePackages();

	
	//receiveUdpMessage();

	//Run updates for the lobbies, should be one thread per lobby
	for (size_t i = 0; i < m_lobbys.size(); i++)
	{
		m_lobbys.at(i)->run();
	}

	imguiProperties();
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
			ImGui::Indent(15.0f);
			ImGui::BulletText(lobbyInfo.c_str());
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
	if (m_firstClient)
	{
		m_udpThread = new std::thread(&Server::receiveUdpMessage, this);
		m_firstClient = false;
	}
	

	ThreadPool::getInstance()->queue([this]
		{
			std::shared_ptr<sf::TcpSocket> cSocket = std::make_shared<sf::TcpSocket>();
			std::shared_ptr<sf::UdpSocket> cUdpSocket = std::make_shared<sf::UdpSocket>();
			sf::Socket::Status acceptingStatus = m_listenSocket.accept(*cSocket);
			bool succeeded = false;
			Client client;

			std::string clientInfo = "Client ID: ";

			SnapShot ss;
			sf::Packet packet;
			switch (acceptingStatus)
			{
			case sf::Socket::Done:
				client.cSocket = cSocket;
				//client.cUdpSocket = cUdpSocket;
				//client.cSocket->setBlocking(false);
				client.clientId = nextClientId++;
				client.cConnected = true;

				//Add the client to our list of clients
				m_clients.push_back(client);
				//m_pings.push_back(std::chrono::time_point<std::chrono::high_resolution_clock>());


				//Send the client Id to the client, is there a better way to know who is sending it?
				clientInfo.append(std::to_string(client.clientId) + '\n');
				clientInfo.append(getLobbyInfoString());
				ss.chatMessage = clientInfo;
				packet << ss;
				client.cSocket->send(packet);

				//Output
				std::cout << client.cName << "(" << client.clientId << ")" << " connected to server" << std::endl;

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

void Server::receiveMessage(Client client)
{
	std::cout << "Hello I am a thread and I am receiving packages at clientId " << client.clientId << std::endl;
	while (client.cConnected)
	{
		//Receive the packet
		sf::Packet incomingPacket;

		ClientToServerMessage csm;

		sf::Socket::Status status = client.cSocket->receive(incomingPacket);

		switch (status)
		{
		case sf::Socket::Done:
			//std::cout << "Received packet!" << std::endl;
			//Peek and push to correct lobby
			incomingPacket >> csm;

			if (csm.iLobby == UINT8_MAX)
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
			break;
		case sf::Socket::NotReady:
			std::cout << "Error receiving packet from " << csm.clientId << "not ready" << std::endl;
			break;
		case sf::Socket::Partial:
			std::cout << "Error receiving packet from " << csm.clientId << "Partial" << std::endl;
			break;
		case sf::Socket::Disconnected:
			std::cout << "Client " << client.clientId << " disconnected" << std::endl;
			client.cSocket->disconnect();
			if (!removeClient(client.clientId))
			{
				std::cout << "Error removing client " << client.clientId << " client not found" << std::endl;
			}
			client.cConnected = false;
			break;
		case sf::Socket::Error:
			std::cout << "Error receiving packet from " << csm.clientId << "Error" << std::endl;
			break;
		default:
			std::cout << "Error receiving packet from " << csm.clientId << "Unhandled" << std::endl;
			break;
		}
	}
}

void Server::receiveUdpMessage()
{
	//std::cout << "Hello I am a thread and I am receiving UDP packages " << std::endl;
	//client.cUdpSocket->bind(SERVER_PORT);
	

	while (true)
	{
		//Receive the packet
		sf::Packet incomingPacket;

		//ClientToServerMessage csm;
		PlayerPosition pp;

		sf::IpAddress sender;
		unsigned short port;
		//sf::Socket::Status status = client.cUdpSocket->receive(incomingPacket, sender, port);
		sf::Socket::Status status = m_udpSocket->receive(incomingPacket, sender, port);
		//m_udpSocket.send(incomingPacket, sender, port);

		//if ()

		//std::cout << "IP: " << sender << " Port: " << port << "\n";

		switch (status)
		{
		case sf::Socket::Done:
			//std::cout << "Received packet!" << std::endl;
			//Peek and push to correct lobby
			incomingPacket >> pp;

			if (pp.lobbyIndex == UINT8_MAX)
			{
				std::cout << pp.playerName << " x: " << pp.position.x << " y: " << pp.position.y << " z: " << pp.position.z << "\n";
			}
			else
			{
				for (size_t i = 0; i < m_lobbys.size(); i++)
				{
					if (m_lobbys.at(i)->getID() == pp.lobbyIndex)
					{
						std::shared_ptr<Player> player = m_lobbys.at(i)->getPlayer(pp.clientId);
						player->setPos(pp.position);
						player->setRot(pp.rotation);
						player->setIpAndPort(sender, port);
						break;
					}
				}
			}

			break;
		case sf::Socket::NotReady:
			std::cout << "Error receiving packet from " << pp.playerName << " : Not ready" << std::endl;
			break;
		case sf::Socket::Partial:
			std::cout << "Error receiving packet from " << pp.playerName << " : Partial" << std::endl;
			break;
		case sf::Socket::Disconnected:
			std::cout << "Error receiving packet from " << pp.playerName << " : Disconnected" << std::endl;
			break;
		case sf::Socket::Error:
			std::cout << "Error receiving packet from " << pp.playerName << " : Error" << std::endl;
			break;
		default:
			std::cout << "Error receiving packet from " << pp.playerName << " : Unhandled" << std::endl;
			break;
		}
	}
}

void Server::activateClientThread(Client client)
{
	client.cThread = new std::thread(&Server::receiveMessage, this, client);
	//client.cUdpThread = new std::thread(&Server::receiveUdpMessage, this, client);
}

bool Server::isAlive() const
{
	return m_alive;
}