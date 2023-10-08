#pragma once
#include "ProtocolConnection.h"
#include "TcpConnection.h"
#include "UdpConnection.h"

class ClientConnection
{
private:
	ClientId m_id;
	sf::IpAddress m_ipAddress;
	unsigned short m_udpPort = 0;
	UdpConnection* m_udp = nullptr;
	TcpConnection m_tcp;

public:

public:
	ClientId getId() const;
	sf::IpAddress getIpAddress() const;

	bool isConnected();

	static sf::Packet createMessage(int id);
	void send(int id, ProtocolMode mode = ProtocolMode::TCP);
	void send(sf::Packet& packet, ProtocolMode mode = ProtocolMode::TCP);
	template<typename STRUCT>
	void send(int id, const STRUCT& data, ProtocolMode mode = ProtocolMode::TCP);
	bool receive(int& id, sf::Packet& packet);

	void disconnect();

	ClientConnection(ClientId id, std::unique_ptr<sf::TcpSocket> tcpSocket, UdpConnection* udpSocket);
};

template<typename STRUCT>
inline void ClientConnection::send(int id, const STRUCT& data, ProtocolMode mode)
{
	sf::Packet packet = createMessage(id);
	packet.append((char*)&data, sizeof(STRUCT));
	send(packet, mode);
}
