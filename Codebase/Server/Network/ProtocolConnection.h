#pragma once

// Identifier for clients.
// Not used in this file but other classes which includes this file needs it.
typedef int ClientId;

enum class ProtocolMode {
	TCP,
	UDP
};

class DataConnection {
private:
	sf::Socket* m_socket = nullptr;
	MutexProtected<bool> m_isConnected;

	std::unique_ptr<std::thread> m_receiverThread;
	MutexProtected<std::queue<sf::Packet>> m_receivedPacketQueue;

	std::unique_ptr<std::thread> m_senderThread;
	MutexProtected<std::queue<sf::Packet>> m_sendPacketQueue;

private:
	virtual sf::Socket::Status socketSend(sf::Packet& packet) = 0;
	virtual sf::Socket::Status socketReceive(sf::Packet& packet) = 0;
	virtual void socketDisconnect() = 0;

	void receiveMessages();
	void sendMessages();

	void joinThreads();

protected:
	void connect(sf::Socket* socket);

public:
	bool isConnected();

	void disconnect();

	void send(const sf::Packet& packet);
	bool receive(sf::Packet& packet);

	DataConnection(sf::Socket* socket = nullptr);
	~DataConnection();
};

class TcpConnection : public DataConnection
{
private:
	std::unique_ptr<sf::TcpSocket> m_socket;
private:
	sf::Socket::Status socketSend(sf::Packet& packet) override;
	sf::Socket::Status socketReceive(sf::Packet& packet) override;
	void socketDisconnect() override;
public:
	bool connect(sf::IpAddress ipAddress, unsigned short port, sf::Time timeout = sf::Time::Zero);

	TcpConnection();
	TcpConnection(std::unique_ptr<sf::TcpSocket> socket);
	~TcpConnection();
};

class UdpConnection : public DataConnection
{
private:
	std::unique_ptr<sf::UdpSocket> m_socket;
	sf::IpAddress m_ipAddress;
	unsigned short m_port = 0;

private:
	sf::Socket::Status socketSend(sf::Packet& packet) override;
	sf::Socket::Status socketReceive(sf::Packet& packet) override;
	void socketDisconnect() override;

public:
	bool connect(sf::IpAddress ipAddress, unsigned short port);

	UdpConnection();
	UdpConnection(std::unique_ptr<sf::UdpSocket> socket, sf::IpAddress ipAddress, unsigned short port);
	~UdpConnection();
};


