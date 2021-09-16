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
	const sf::IpAddress localIp = sf::IpAddress::getPublicAddress();
	std::cout << "Attempting listening on: " << localIp.toString() << std::endl;
	sf::Socket::Status listeningStatus = socketListener.listen(27020, localIp);
	if ( listeningStatus != sf::Socket::Done)
	{
		std::cout << "error listening: " << listeningStatus << std::endl;
		m_alive = false;
	}

	sf::TcpSocket client;

	while (true)
	{
		if (socketListener.accept(client) != sf::Socket::Done) {
			//std::cout << "error connecting to client" << std::endl;
			m_alive = false;
		}
	}
}

bool Server::IsAlive() const
{
	return m_alive;
}