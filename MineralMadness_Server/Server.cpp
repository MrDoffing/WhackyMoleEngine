#include "pch.h"
#include "Server.h"

//void Server::handlePackage(PacketWithIndex msg)
//{
//	//Thinking something like this, but you know with real structure
//	std::string incomingString;
//	msg.packet >> incomingString;
//
//	if (std::strcmp(incomingString.c_str(), "Hello server!") == 0)
//	{
//		std::cout << incomingString.c_str() << std::endl;
//
//		sendString("Hello client!", msg.clientIndex);
//	}
//	else if (std::strcmp(incomingString.c_str(), "pong") == 0)
//	{
//		std::chrono::time_point<std::chrono::high_resolution_clock> pong = std::chrono::high_resolution_clock::now();
//
//		std::chrono::duration<double> elapsed_seconds = pong - m_pings.at(msg.clientIndex);
//
//		std::cout << "Latency: " << elapsed_seconds.count() << std::endl;
//	}
//	else
//	{
//		std::cout << "Unhandled package" << std::endl;
//	}
//}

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
		if (tempStr.substr(0, 5) == "/join")
		{
			std::string lobbyNrStr = tempStr.substr(6, tempStr.size());
			int iLobby = std::stoi(lobbyNrStr);

			joinLobby(getClient(csm.clientId), iLobby);
		}
		else if (tempStr.substr(0, 12) == "/getLobbyList")
		{
			//sendLobbyList(getClient(clientId));
		}
		else if (tempStr.substr(0, 5) == "/ping")
		{
			sendString("/retPing", csm.clientId);
		}
		else if (tempStr.substr(0, 8) == "/retPing")
		{
			receivePing();
		}
		else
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

bool Server::CreateLobby()
{
	bool result = false;

	int id = -1;
	//Find the lowest lobbyID we can use
	for (int iterId = 0; iterId < 128; iterId++)
	{
		bool exists = false;
		for (int iterLobby = 0; iterLobby < m_lobbys.size(); iterLobby++)
		{
			if (m_lobbys.at(iterLobby)->GetID() == iterId)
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

		std::shared_ptr<Lobby> lobby(new Lobby(lobbyName, id));
		m_lobbys.push_back(lobby);

		result = true;
	}

	return result;
}

bool Server::RemoveLobby(int id)
{
	bool result = false;
	size_t nrOfLobbies = m_lobbys.size();

	for (int i = 0; i < nrOfLobbies; i++)
	{
		if (m_lobbys.at(i)->GetID() == id)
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
		if (m_lobbys.at(i)->GetID() == lobbyId)
		{
			//Transfer ownership of pointer
			m_lobbys.at(i)->AddPlayer(client.cSocket, client.cName);

			//Output info
			std::cout << client.cName << " (" << client.clientId << ") " << "has been transfered to lobby " << lobbyId << std::endl;

			//Inform client of the transfer
			std::string iLobbyStr = "Lobby ID: " + std::to_string(lobbyId);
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

void Server::ping(unsigned int clientIndex)
{
	sendString("ping", clientIndex);
	m_pings.at(clientIndex) = std::chrono::high_resolution_clock::now();
	std::cout << "ping" << std::endl;
}

sf::Socket::Status Server::sendString(std::string str, const unsigned int iClient)
{
	sf::Packet packet;
	packet << str.c_str();
	sf::Socket::Status status;

	status = getClient(iClient).cSocket->send(packet);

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
	return removed;
}

Client Server::getClient(int clientId)
{
	for (size_t i = 0; i < m_clients.size(); i++)
	{
		if (m_clients.at(i).clientId == clientId)
		{
			return m_clients.at(i);
		}
	}
	return Client();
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

Server::Server()
{
	m_alive = true;

	sf::Socket::Status listeningStatus = m_listenSocket.listen(25565);
	if (listeningStatus != sf::Socket::Done)
	{
		std::cout << "error listening: " << listeningStatus << std::endl;
		m_alive = false;
	}
	m_listenSocket.setBlocking(false); //Threads no longer blocked until finished with task

	//receiverThread = std::thread(&Server::receiveMessages, this);

	CreateLobby();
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
	m_timer.reset();

	std::chrono::time_point<std::chrono::high_resolution_clock> lap = std::chrono::high_resolution_clock::now();

	std::chrono::microseconds ticktime(int((1.0 / SERVER_TICK_RATE) * 1000000));

	std::cout << "Sleeptime: " << ticktime.count() << " us" << std::endl;

	//temporary things to make sure the thing works REMOVE ME
	std::chrono::time_point<std::chrono::high_resolution_clock> testLap;

	//While the server is supposed to run
	while (m_alive)
	{
		m_timer.update();

		//Accept an incoming client if any
		acceptClient();

		//Ping clients
		if (!m_waitingForPing)
			sendPing();

		//Handle all packages received so far
		handlePackages();

		//Run updates for the lobbies, should be one thread per lobby
		for (size_t i = 0; i < m_lobbys.size(); i++)
		{
			m_lobbys.at(i)->run();
		}

		//Wait for the next tick, messages will still be received and added to the stack
		std::this_thread::sleep_for(ticktime - std::chrono::high_resolution_clock::duration(std::chrono::high_resolution_clock::now() - lap));

		std::chrono::high_resolution_clock::duration temp((std::chrono::high_resolution_clock::now() - lap));
		//std::cout << "laptime: " << std::chrono::duration_cast<std::chrono::microseconds>(temp).count() << " us" << std::endl;
		lap = std::chrono::high_resolution_clock::now();
	}
}

void Server::sendPing()
{
	for (unsigned int i = 0; i < m_clients.size(); i++)
	{
		m_waitingForPing = true;
		//std::cout << "m_waitingForPing = true" << std::endl;
		m_sendTime = std::chrono::steady_clock::now();
		//std::cout << "Sending ping at: " << m_sendTime << "ms\n";
		sendString("/ping", m_clients.at(i).clientId);
	}
}

void Server::receivePing()
{
	m_waitingForPing = false;
	//std::cout << "m_waitingForPing = false" << std::endl;
	std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
	std::chrono::duration<double, std::milli> pingTime = now - m_sendTime;
	//double pingTime = std::chrono::high_resolution_clock::duration(std::chrono::high_resolution_clock::now() - m_sendTime).count();
	//std::cout << "Receiving ping at: " << m_timer.getTimePassedAsMilliseconds() << "ms\n";
	m_pingTime = pingTime.count() / 2.0;
	std::cout << "Ping to client: " << m_pingTime << "ms\n";
}

void Server::acceptClient()
{
	ThreadPool::getInstance()->queue([this]
		{
			std::shared_ptr<sf::TcpSocket> cSocket = std::make_shared<sf::TcpSocket>();
			sf::Socket::Status acceptingStatus = m_listenSocket.accept(*cSocket);
			bool succeeded = false;
			Client client;
			std::string clientInfo = "Client ID: ";
			sf::Packet packet;
			switch (acceptingStatus)
			{
			case sf::Socket::Done:
				client.cSocket = cSocket;
				//client.cSocket->setBlocking(false);
				client.clientId = nextClientId++;
				client.cConnected = true;

				//Add the client to our list of clients
				m_clients.push_back(client);
				//m_pings.push_back(std::chrono::time_point<std::chrono::high_resolution_clock>());


				//Send the client Id to the client, is there a better way to know who is sending it?
				clientInfo.append(std::to_string(client.clientId));
				packet << clientInfo;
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

void Server::receiveMessages()
{/*
	while (m_alive)
	{
		for (size_t i = 0; i < m_clients.size(); i++)
		{
			{
				//Receive the packet
				sf::Packet incomingPacket;
				//old
				//ClientToServerMessage csm;

				//new
				std::vector<ClientToServerMessage> arrayMsg;

				sf::Socket::Status status = m_clients.at(i).cSocket->receive(incomingPacket);

				switch (status)
				{
				case sf::Socket::Done:
					std::cout << "Received packet!" << std::endl;
					//Peek and push to correct lobby
					incomingPacket >> arrayMsg;

					if (arrayMsg.at(0).iLobby == UINT8_MAX)
					{
						m_receivedMessages.push_back(arrayMsg.at(0)); //Should be atomic and be support during MT
					}
					else
					{
						for (size_t i = 0; i < m_lobbys.size(); i++)
						{
							if (m_lobbys.at(i)->GetID() == arrayMsg.at(0).iLobby)
							{
								m_lobbys.at(i)->pushBackPacket(arrayMsg.at(0));
								break;
							}
						}
					}
					break;
				case sf::Socket::NotReady:
					//std::cout << "Error receiving packet from " << csm.clientId << "not ready" << std::endl;
					break;
				case sf::Socket::Partial:
					std::cout << "Error receiving packet from " << arrayMsg.at(0).clientId << "Partial" << std::endl;
					break;
				case sf::Socket::Disconnected:
					std::cout << "Client " << i << " disconnected" << std::endl;
					m_clients.at(i).cSocket->disconnect();
					m_clients.erase(m_clients.begin() + i);
					break;
				case sf::Socket::Error:
					std::cout << "Error receiving packet from " << arrayMsg.at(0).clientId << "Error" << std::endl;
					break;
				default:
					std::cout << "Error receiving packet from " << arrayMsg.at(0).clientId << "Unhandled" << std::endl;
					break;
				}
			}
		}
	}*/
}

void Server::receiveMessage(Client client)
{
	std::cout << "Hello I am a thread and I am receiving packages at clientId " << client.clientId << std::endl;
	while (client.cConnected)
	{
		//Receive the packet
		sf::Packet incomingPacket;

		//ClientToServerMessage csm;
		//new
		std::vector<ClientToServerMessage> arrayMsg;
		int nrElements;

		sf::Socket::Status status = client.cSocket->receive(incomingPacket);

		switch (status)
		{
		case sf::Socket::Done:
			std::cout << "Received packet!" << std::endl;
			//Peek and push to correct lobby
			incomingPacket >> nrElements;
			incomingPacket >> arrayMsg;

			if (arrayMsg.at(0).iLobby == UINT8_MAX)
			{
				m_receivedMessages.push_back(arrayMsg.at(0)); //Should be atomic and be support during MT
			}
			else
			{
				for (size_t i = 0; i < m_lobbys.size(); i++)
				{
					if (m_lobbys.at(i)->GetID() == arrayMsg.at(0).iLobby)
					{
						m_lobbys.at(i)->pushBackPacket(arrayMsg.at(0));
						break;
					}
				}
			}
			break;
		case sf::Socket::NotReady:
			std::cout << "Error receiving packet from " << arrayMsg.at(0).clientId << "not ready" << std::endl;
			break;
		case sf::Socket::Partial:
			std::cout << "Error receiving packet from " << arrayMsg.at(0).clientId << "Partial" << std::endl;
			break;
		case sf::Socket::Disconnected:
			std::cout << "Client " << client.clientId << " disconnected" << std::endl;
			client.cSocket->disconnect();
			removeClient(client.clientId);
			break;
		case sf::Socket::Error:
			std::cout << "Error receiving packet from " << arrayMsg.at(0).clientId << "Error" << std::endl;
			break;
		default:
			std::cout << "Error receiving packet from " << arrayMsg.at(0).clientId << "Unhandled" << std::endl;
			break;
		}
	}
}

void Server::activateClientThread(Client client)
{
	client.cThread = new std::thread(&Server::receiveMessage, this, client);
}

bool Server::IsAlive() const
{
	return m_alive;
}