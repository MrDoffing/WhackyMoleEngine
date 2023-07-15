#include "pch.h"
#include "Network.h"

void Network::listenForConnections()
{
	std::unique_ptr<sf::TcpSocket> tcpSocket = std::make_unique<sf::TcpSocket>();
	sf::Socket::Status tcpStatus = m_tcpListener.accept(*tcpSocket);
	switch (tcpStatus)
	{
	case sf::Socket::Done: {
		std::unique_ptr<sf::UdpSocket> udpSocket;
		if (createUdpSocket(tcpSocket->getRemoteAddress(), tcpSocket->getLocalPort(), udpSocket)) {
			std::shared_ptr<ClientConnection> client = std::make_shared<ClientConnection>(genClientId(), std::move(tcpSocket), std::move(udpSocket));
			m_clients.push_back(client);
			printf("Client connected to server. IpAddress: %s Port: %i\n", client->getIpAddress().toString().c_str(), client->getPort());
			onConnect(client);
		}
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

bool Network::createUdpSocket(sf::IpAddress ipAddress, unsigned short port, std::unique_ptr<sf::UdpSocket>& socket)
{
	bool success = false;
	socket = std::make_unique<sf::UdpSocket>();
	//sf::Socket::Status status = socket->bind(port, ipAddress);
	sf::Socket::Status status = socket->bind(port);
	switch (status)
	{
	case sf::Socket::Done:
		success = true;
		break;
	case sf::Socket::NotReady:
	case sf::Socket::Partial:
	case sf::Socket::Disconnected:
	case sf::Socket::Error:
	default:
		LOG_WARNING_CODE("Failed creating udp socket!", int(status));
		break;
	}

	return success;
}

ClientId Network::genClientId()
{
	return m_clientIdentifierCounter++;
}

//void Network::receiveMessages()
//{
//	while (true)
//	{
//		if (m_socketReceiveSelector.wait(sf::seconds(1.f))) {
//			for (size_t i = 0; i < m_clients.size(); i++)
//			{
//				if (m_socketReceiveSelector.isReady(m_clients[i]->m_tcpSocket)) {
//
//				}
//				if (m_socketReceiveSelector.isReady(m_clients[i]->m_udpSocket)) {
//
//				}
//			}
//			sf::Packet packet;
//			sf::Socket::Status status =
//
//		}
//
//	}
//}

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
			m_clients.erase(m_clients.begin() + i);
		}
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
}