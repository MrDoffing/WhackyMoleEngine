#pragma once
#include "ProtocolConnection.h"

class UdpConnection {
private:

	sf::UdpSocket m_socket;
	MutexProtected<bool> m_isConnected;

	std::unique_ptr<std::thread> m_receiverThread;
	MutexProtected<std::list<ProtocolMessage>> m_receivedPacketQueue;

	std::unique_ptr<std::thread> m_senderThread;
	MutexProtected<std::queue<ProtocolMessage>> m_sendPacketQueue;

private:
	void receiveMessages();
	void sendMessages();

	void joinThreads();

public:
	const sf::UdpSocket& getSocket() const;
	bool isConnected();

	void connect(unsigned short port);
	void disconnect();

	void send(sf::Packet& packet, sf::IpAddress ipAddress, unsigned short port);
	bool receive(ProtocolMessage& packet);
	bool receive(sf::Packet& packet, sf::IpAddress ipAddress, unsigned short port);

	UdpConnection();
	~UdpConnection();
};