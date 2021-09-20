#include "pch.h"
#include "Server.h"

void Server::handlePackage(Message msg)
{
	//Thinking something like this, but you know with real structure
	std::string incomingString;
	msg.packet >> incomingString;

	if (std::strcmp(incomingString.c_str(), "Hello server!") == 0)
	{
		std::cout << incomingString.c_str() << std::endl;

		sendString("Hello client!", msg.clientIndex);
	}
	else if (std::strcmp(incomingString.c_str(), "pong") == 0)
	{
		std::chrono::time_point<std::chrono::high_resolution_clock> pong = std::chrono::high_resolution_clock::now();

		std::chrono::duration<double> elapsed_seconds = pong - m_pings.at(msg.clientIndex);

		std::cout << "Latency: " << elapsed_seconds.count() << std::endl;
	}
	else
	{
		std::cout << "Unhandled package" << std::endl;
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
	if (iClient >= m_clients.size())
	{
		std::cout << "Client index exceeds number of clients in sendString function" << std::endl;
		return sf::Socket::Status::Error;
	}
	sf::Packet packet;
	packet << str.c_str();
	sf::Socket::Status status;

	status = m_clients.at(iClient)->send(packet);

	if (status != sf::Socket::Status::Done)
	{
		std::cout << "Failed sending packet." << std::endl;
	}
	return status;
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
}

Server::~Server()
{
	m_alive = false;
	for (size_t i = 0; i < m_clients.size(); i++)
	{
		m_clients.at(i)->disconnect();
	}
	m_listenSocket.close();
}

void Server::run()
{
	ThreadPool* tp = ThreadPool::getInstance();
	//While the server is supposed to run
	while (m_alive)
	{
		//Accept an incoming client
		//tp->queue([this] {
		acceptClient();
		//});

	//If we have clients, receive messages
		if (m_clients.size()) {

			receiveMessage();

			//For testing purposes
			while (receivedMessages.size())
			{
				handlePackage(receivedMessages.front());
				receivedMessages.pop_front();
			}
		}
	}
}

bool Server::acceptClient()
{
	std::shared_ptr<sf::TcpSocket> client = std::make_shared<sf::TcpSocket>();
	sf::Socket::Status acceptingStatus = m_listenSocket.accept(*client);
	switch (acceptingStatus)
	{
	case sf::Socket::Done:
		m_clients.push_back(client);
		m_pings.push_back(std::chrono::time_point<std::chrono::high_resolution_clock>());
		return true;
		break;
	case sf::Socket::NotReady:
		return false;
		break;
	case sf::Socket::Partial:
		std::cout << "error partial connecting to client" << std::endl;
		return false;
		break;
	case sf::Socket::Disconnected:
		std::cout << "error disconnected while connecting to client" << std::endl;
		return false;
		break;
	case sf::Socket::Error:
		std::cout << "error connecting to client" << std::endl;
		return false;
		break;
	default:
		std::cout << "Unhandled connection error at acceptClient()" << std::endl;
		return false;
		break;
	}
}

void Server::receiveMessage()
{
	ThreadPool::getInstance()->queue([this]
		{
			for (size_t i = 0; i < m_clients.size(); i++)
			{
				//Receive the package
				sf::Packet packet;
				m_clients.at(i)->receive(packet);

				Message msg;
				msg.clientIndex = (unsigned int)i;
				msg.packet = packet;

				receivedMessages.push_back(msg); //Should be atomic and support MT

				//Peek and 
			}
		});
}

bool Server::IsAlive() const
{
	return m_alive;
}