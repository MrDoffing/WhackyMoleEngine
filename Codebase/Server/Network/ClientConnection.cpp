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

unsigned short ClientConnection::getPort() const
{
	return m_port;
}

bool ClientConnection::isConnected()
{
	return m_tcp.isConnected() && m_udp.isConnected();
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

void ClientConnection::send(const sf::Packet& packet, ProtocolMode mode)
{
	switch (mode)
	{
	case ProtocolMode::TCP:
		m_tcp.send(packet);
		break;
	case ProtocolMode::UDP:
		m_udp.send(packet);
		break;
	}
}

bool ClientConnection::receive(int& id, sf::Packet& packet)
{
	if (m_tcp.receive(packet) || m_udp.receive(packet)) {
		packet >> id;
		return true;
	}
	return false;
}

void ClientConnection::disconnect()
{
	m_tcp.disconnect();
	m_udp.disconnect();
}

ClientConnection::ClientConnection(ClientId id, std::unique_ptr<sf::TcpSocket> tcpSocket, std::unique_ptr<sf::UdpSocket> udpSocket) : 
	m_id(id), 
	m_ipAddress(tcpSocket->getRemoteAddress()),
	m_port(tcpSocket->getRemotePort()),
	m_localPort(tcpSocket->getLocalPort()),
	m_udp(std::move(udpSocket), m_ipAddress, m_localPort),
	m_tcp(std::move(tcpSocket))
{

}
