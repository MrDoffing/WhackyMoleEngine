#include "pch.h"
#include "ClientConnection.h"

ClientId ClientConnection::getId() const
{
	return m_id;
}

sf::IpAddress ClientConnection::getIpAddress() const
{
	return m_ipAddress;
}

bool ClientConnection::isConnected()
{
	return m_tcp.isConnected();
}

sf::Packet ClientConnection::createMessage(int id)
{
	sf::Packet packet;
	packet << id;
	return packet;
}

void ClientConnection::send(int id, ProtocolMode mode)
{
	sf::Packet packet;
	packet << id;
	send(packet, mode);
}

void ClientConnection::send(sf::Packet& packet, ProtocolMode mode)
{
	if (!m_tcp.isConnected())
		return; // not connected to client
	switch (mode)
	{
	case ProtocolMode::TCP:
		m_tcp.send(packet);
		break;
	case ProtocolMode::UDP:
		//m_udp->send(packet, m_ipAddress, m_udpPort);
		m_tcp.send(packet);
		break;
	}
}

bool ClientConnection::receive(int& id, sf::Packet& packet)
{
	if (m_tcp.receive(packet) || m_udp->receive(packet, m_ipAddress, m_udpPort)) {
		packet >> id;
		if (id == -2) {
			packet >> m_udpPort; // which udp port is the client listening on.
			std::cout << "Client " << m_id << " received udp listening port: " << m_udpPort << std::endl;
			return false; // take received packet
		}
		return true;
	}
	return false;
}

void ClientConnection::disconnect()
{
	m_tcp.disconnect();
}

ClientConnection::ClientConnection(ClientId id, std::unique_ptr<sf::TcpSocket> tcpSocket, UdpConnection* udpSocket) :
	m_id(id), 
	m_ipAddress(tcpSocket->getRemoteAddress()),
	m_udp(udpSocket),
	m_tcp(std::move(tcpSocket))
{

}
