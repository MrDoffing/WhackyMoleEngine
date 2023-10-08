#pragma once
#include "ProtocolConnection.h"

class ClientConnection
{
private:
	ClientId m_id;
	sf::IpAddress m_ipAddress;
	unsigned short m_port;
	unsigned short m_localPort;
	UdpConnection m_udp;
	TcpConnection m_tcp;

public:

public:
	ClientId getId() const;
	sf::IpAddress getIpAddress() const;
	unsigned short getPort() const;

	bool isConnected();

	static sf::Packet createMessage(int id);
	void send(int id, ProtocolMode mode = ProtocolMode::TCP);
	void send(const sf::Packet& packet, ProtocolMode mode = ProtocolMode::TCP);
	template<typename STRUCT>
	void send(int id, const STRUCT& data, ProtocolMode mode = ProtocolMode::TCP);
	bool receive(int& id, sf::Packet& packet);

	void disconnect();

	ClientConnection(ClientId id, std::unique_ptr<sf::TcpSocket> tcpSocket, std::unique_ptr<sf::UdpSocket> udpSocket);
};

template<typename STRUCT>
inline void ClientConnection::send(int id, const STRUCT& data, ProtocolMode mode)
{
	sf::Packet packet = createMessage(id);
	packet.append((char*)&data, sizeof(STRUCT));
	send(packet, mode);
}
