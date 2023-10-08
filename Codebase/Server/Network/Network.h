#pragma once
#include "ClientConnection.h"
#include "TcpConnection.h"
#include "UdpConnection.h"

class Network
{
private:
	sf::TcpListener m_tcpListener;

	UdpConnection m_udpConnection;

	int m_clientIdentifierCounter = 0;
	std::vector<std::shared_ptr<ClientConnection>> m_clients;

private:
	virtual void onConnect(std::shared_ptr<ClientConnection> client) = 0;
	virtual void onDisconnect(std::shared_ptr<ClientConnection> client) = 0;
	virtual void onMessage(const std::shared_ptr<ClientConnection>& client, int id, sf::Packet packet) = 0;

	void listenForConnections();

	ClientId genClientId();

public:

	void update(double dt);

	void disconnectAll();

	Network();
	~Network();
};