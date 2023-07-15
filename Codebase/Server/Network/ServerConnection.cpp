#include "pch.h"
#include "ServerConnection.h"

void ServerConnection::connect(sf::IpAddress ipAddress, unsigned short port, sf::Time timeout)
{
	if (m_isConnected || m_connectThread.get() != nullptr)
		return; // already connected or trying to connect. Skip call.

	// Will start background thread to connect to server.
	// Need to check if m_tcp and m_udp is connected to know if it was successfull.
	m_connectThread = std::make_unique<std::thread>(&ServerConnection::connectSockets, this, ipAddress, port, timeout);
}

void ServerConnection::disconnect()
{
	m_isConnected = false;
	onDisconnect();
	m_tcp.disconnect();
	m_udp.disconnect();
	m_clientId = -1;
}

void ServerConnection::connectSockets(sf::IpAddress ipAddress, unsigned short port, sf::Time timeout)
{
	bool tcpSuccessfull = false, udpSuccessfull = false;
	tcpSuccessfull = m_tcp.connect(ipAddress, port, timeout);
	udpSuccessfull = m_udp.connect(ipAddress, port);
	if (!tcpSuccessfull || !udpSuccessfull) {
		// disconnect both sockets if one failed
		m_tcp.disconnect();
		m_udp.disconnect();
	}
}

void ServerConnection::update(double dt)
{
	if (m_isConnected) {
		if (m_tcp.isConnected() && m_udp.isConnected()) { // if connected
			// forward messages
			int id;
			sf::Packet packet;
			while (m_tcp.receive(packet) || m_udp.receive(packet))
			{
				packet >> id;
				if (id == -1) { // set client id
					packet >> m_clientId;
				}
				else {
					onMessage(id, std::move(packet));
				}
			}
		}
		else {
			// disconnect if protocol lost connection
			disconnect();
		}
	}
	else {
		// Check connection
		bool connectionAttemptFinished = (m_connectThread.get() != nullptr && m_connectThread->joinable());
		if (connectionAttemptFinished) {
			m_connectThread->join();
			m_connectThread.reset();
			if (m_tcp.isConnected() && m_udp.isConnected()) { // if protocols connected
				m_isConnected = true;
				onConnect();
			}
			else { // failed connecting
				onConnectAttemptFailure();
			}
		}
	}
}

bool ServerConnection::isConnected() const
{
	return m_isConnected;
}

ServerConnection::ServerConnection()
{
}

ClientId ServerConnection::getClientId() const
{
	return m_clientId;
}

sf::Packet ServerConnection::createMessage(int id)
{
	sf::Packet packet;
	packet << id;
	return packet;
}

void ServerConnection::send(const sf::Packet& packet, ProtocolMode mode)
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

void ServerConnection::send(int id, ProtocolMode mode)
{
	send(createMessage(id), mode);
}
