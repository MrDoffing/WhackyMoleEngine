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
	m_udp.connect(sf::UdpSocket::AnyPort);
	m_tcp.connect(ipAddress, port, timeout);
}

void ServerConnection::update(double dt)
{
	if (m_isConnected) {
		if (m_tcp.isConnected() && m_udp.isConnected()) { // if connected
			// forward messages
			int id;
			sf::Packet packet;
			while (m_tcp.receive(packet) || m_udp.receive(packet, m_tcp.getSocket()->getRemoteAddress(), NETWORK_PORT))
			{
				packet >> id;
				if (id == -1) { // set client id
					packet >> m_clientId;
					std::cout << "Received ClientId: " << m_clientId << " from server." << std::endl;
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
			if (m_tcp.isConnected()) { // if tcp connected
				m_isConnected = true;
				send(-2, m_udp.getSocket().getLocalPort()); // send which udp port client is listening on.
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

ServerConnection::~ServerConnection()
{
	m_udp.disconnect();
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

void ServerConnection::send(sf::Packet& packet, ProtocolMode mode)
{
	if (!m_tcp.isConnected())
		return; // not connected to server
	switch (mode)
	{
	case ProtocolMode::TCP:
		m_tcp.send(packet);
		break;
	case ProtocolMode::UDP:
		m_udp.send(packet, m_tcp.getSocket()->getRemoteAddress(), NETWORK_PORT);
		break;
	}
}

void ServerConnection::send(int id, ProtocolMode mode)
{
	sf::Packet packet = createMessage(id);
	send(packet, mode);
}
