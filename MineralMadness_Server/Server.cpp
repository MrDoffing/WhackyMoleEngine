#include "Server.h"

Server::Server()
{
	m_alive = true;
	sf::Socket::Status listeningStatus = m_listenSocket.listen(25565);
	if (listeningStatus != sf::Socket::Done)
	{
		std::cout << "error listening: " << listeningStatus << std::endl;
		m_alive = false;
	}
}

Server::~Server()
{
	m_alive = false;
}

void Server::run()
{
	//While the server is supposed to run
	while (m_alive)
	{
		//Accept an incoming client
		acceptClient();

		//If we have clients, receive messages
		if (m_clients.size()) {
			receiveMessage();

			//For testing purposes
			while (receivedMessages.size())
			{
				std::string tempString;
				sf::Packet packet = receivedMessages.front();
				receivedMessages.pop_front();
				if (packet >> tempString) {
					std::cout << tempString.c_str() << std::endl;
				}
			}
		}
	}
}

bool Server::acceptClient()
{
	std::shared_ptr<sf::TcpSocket> client = std::make_shared<sf::TcpSocket>();
	sf::Socket::Status acceptingStatus = m_listenSocket.accept(*client);
	if (acceptingStatus != sf::Socket::Done) {
		std::cout << "error connecting to client" << std::endl;
		return false;
	}
	m_clients.push_back(client);
	return true;
}

void Server::receiveMessage()
{

	//Client or players?
	for (size_t i = 0; i < m_clients.size(); i++)
	{
		sf::Packet packet;
		m_clients.at(i)->receive(packet);

		receivedMessages.push_back(packet);

		std::string tempString = "Hello Client";

		packet.clear();

		packet << tempString;
		m_clients.at(i)->send(packet);
	}
}

bool Server::IsAlive() const
{
	return m_alive;
}