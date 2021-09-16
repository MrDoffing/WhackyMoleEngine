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
	const sf::IpAddress ip = sf::IpAddress::getPublicAddress();
	std::cout << "Attempting listening on: " << ip.toString() << std::endl;
	sf::Socket::Status listeningStatus = m_listenSocket.listen(25565, ip);
	if (listeningStatus != sf::Socket::Done)
	{
		std::cout << "error listening: " << listeningStatus << std::endl;
		m_alive = false;
	}
	else {
		sf::TcpSocket client;

		while (true)
		{
			if (m_listenSocket.accept(client) != sf::Socket::Done) {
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

bool Server::IsAlive() const
{
	return m_alive;
}