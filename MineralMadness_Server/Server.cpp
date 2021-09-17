#include "Server.h"

Server::Server()
{
	m_alive = true;
}

Server::~Server()
{

}

void Server::run()
{
	sf::Socket::Status listeningStatus = m_listenSocket.listen(25565);
	if (listeningStatus != sf::Socket::Done)
	{
		std::cout << "error listening: " << listeningStatus << std::endl;
		m_alive = false;
	}
	else {
		sf::TcpSocket client;

		while (true)
		{
			sf::Socket::Status acceptingStatus = m_listenSocket.accept(client);
			if (acceptingStatus != sf::Socket::Done) {
				std::cout << "error connecting to client" << std::endl;
				m_alive = false;
			}
			else {
				while (true)
				{
					sf::Packet pack;
					client.receive(pack);

					std::string msg;
					if (pack >> msg) {
						std::cout << msg.c_str() << std::endl;
					}
				}
			}
		}
	}
}

void Server::receiveMessage()
{

	//Client or players?
	/*for (size_t i = 0; i < m_client.size(); i++)
	{
		sf::Packet packet;
		m_client[i].receive(packet);

		receivedMessages.push_back(packet);
	}*/
}

bool Server::IsAlive() const
{
	return m_alive;
}