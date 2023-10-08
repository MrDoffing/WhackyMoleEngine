#include "pch.h"
#include "Network.h"

void Network::listenForConnections()
{
	std::unique_ptr<sf::TcpSocket> tcpSocket = std::make_unique<sf::TcpSocket>();
	sf::Socket::Status tcpStatus = m_tcpListener.accept(*tcpSocket);
	switch (tcpStatus)
	{
	case sf::Socket::Done: {
		sf::IpAddress ipAddress = tcpSocket->getRemoteAddress();
		unsigned short port = tcpSocket->getRemotePort();
		printf("Client connected to server. IpAddress: %s Port: %i\n", ipAddress.toString().c_str(), port);
		std::shared_ptr<ClientConnection> client = std::make_shared<ClientConnection>(genClientId(), std::move(tcpSocket), &m_udpConnection);
		m_clients.push_back(client);
		{ // send id to connected player
			int predefinedId_setClientId = -1; // -1 is reserved for client id
			client->send(predefinedId_setClientId, client->getId());
		}
		onConnect(client);
		break;
	}
	case sf::Socket::NotReady:
		break;
	case sf::Socket::Partial:
		break;
	case sf::Socket::Disconnected:
		break;
	case sf::Socket::Error:
		break;
	default:
		break;
	}
}

ClientId Network::genClientId()
{
	return m_clientIdentifierCounter++;
}

void Network::update(double dt)
{
	// check for connection
	listenForConnections();

	// remove disconnected clients
	for (int i = m_clients.size() - 1; i >= 0; i--) // backwards loop
	{
		if (!m_clients[i]->isConnected()) {
			onDisconnect(m_clients[i]);
			m_clients[i]->disconnect();
			std::cout << "Client " << m_clients[i]->getId() << " disconnected! IpAddress: " << m_clients[i]->getIpAddress().toString() << std::endl;
			m_clients.erase(m_clients.begin() + i);
		}
	}
	if (!m_udpConnection.isConnected()) {
		m_udpConnection.disconnect();
		std::cout << "UDP Socket disconnected!" << std::endl;
	}

	// distribute messages
	for (size_t i = 0; i < m_clients.size(); i++)
	{
		int id;
		sf::Packet packet;
		while (m_clients[i]->receive(id, packet)) {
			onMessage(m_clients[i], id, std::move(packet));
		}
	}
}

void Network::disconnectAll()
{
	for (int i = m_clients.size() - 1; i >= 0; i--) // backwards loop
	{
		onDisconnect(m_clients[i]);
		m_clients[i]->disconnect();
		m_clients.erase(m_clients.begin() + i);
	}
}

Network::Network()
{
	m_tcpListener.setBlocking(false);
	sf::Socket::Status status = m_tcpListener.listen(NETWORK_PORT);
	if (status != sf::Socket::Done) {
		LOG_WARNING_CODE("Failed listening on port " + std::to_string(NETWORK_PORT), status);
	}

	m_udpConnection.connect(NETWORK_PORT);
}

Network::~Network()
{
	m_udpConnection.disconnect();
}
