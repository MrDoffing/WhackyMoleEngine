#pragma once
#include "TcpConnection.h"
#include "UdpConnection.h"

class ServerConnection
{
private:
	ClientId m_clientId = -1;
	bool m_isConnected = false;
	TcpConnection m_tcp;
	UdpConnection m_udp;

	std::unique_ptr<std::thread> m_connectThread;

private:
	virtual void onConnect() = 0;
	virtual void onConnectAttemptFailure() = 0;
	virtual void onDisconnect() = 0;
	virtual void onMessage(int id, sf::Packet packet) = 0;

	void connectSockets(sf::IpAddress ipAddress, unsigned short port, sf::Time timeout);

public:
	/*
	* Returns clientId given by server.
	* Might return -1 if server's client id package hasnt arrived yet. (Refactor code if this becomes a problem)
	*/
	ClientId getClientId() const;
	bool isConnected() const;

	// Asynchrounous Call. Will call onConnect on success or onConnectAttemptFailure if failed.
	void connect(sf::IpAddress ipAddress, unsigned short port, sf::Time timeout = sf::Time::Zero);
	void disconnect();

	void update(double dt);

	sf::Packet createMessage(int id);
	void send(sf::Packet& packet, ProtocolMode mode = ProtocolMode::TCP);
	void send(int id, ProtocolMode mode = ProtocolMode::TCP);
	template<typename STRUCT>
	void send(int id, const STRUCT& data, ProtocolMode mode = ProtocolMode::TCP);

	ServerConnection();
	~ServerConnection();
};

template<typename STRUCT>
inline void ServerConnection::send(int id, const STRUCT& data, ProtocolMode mode)
{
	sf::Packet packet = createMessage(id);
	packet.append((char*)&data, sizeof(STRUCT));
	send(packet, mode);
}