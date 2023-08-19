#pragma once
#include "ClientConnection.h"

#define NETWORK_PORT 25565

class Network
{
private:
	sf::TcpListener m_tcpListener;

	//sf::SocketSelector m_socketReceiveSelector;
	//std::unique_ptr<std::thread> m_receiverThread;

	int m_clientIdentifierCounter = 0;
	std::vector<std::shared_ptr<ClientConnection>> m_clients;

private:
	virtual void onConnect(std::shared_ptr<ClientConnection> client) = 0;
	virtual void onDisconnect(std::shared_ptr<ClientConnection> client) = 0;
	virtual void onMessage(const std::shared_ptr<ClientConnection>& client, int id, sf::Packet packet) = 0;

	void listenForConnections();

	bool createUdpSocket(sf::IpAddress ipAddress, unsigned short port, std::unique_ptr<sf::UdpSocket>& socket);

	ClientId genClientId();

public:

	void update(double dt);

	void disconnectAll();

	Network();
};