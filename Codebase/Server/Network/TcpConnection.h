#pragma once

class TcpConnection {
private:

	std::unique_ptr<sf::TcpSocket> m_socket;
	MutexProtected<bool> m_isConnected;

	std::unique_ptr<std::thread> m_receiverThread;
	MutexProtected<std::queue<sf::Packet>> m_receivedPacketQueue;

	std::unique_ptr<std::thread> m_senderThread;
	MutexProtected<std::queue<sf::Packet>> m_sendPacketQueue;

private:
	void receiveMessages();
	void sendMessages();

	void joinThreads();

	void connect();

public:
	const std::unique_ptr<sf::TcpSocket>& getSocket() const;
	bool isConnected();

	void connect(sf::IpAddress ipAddress, unsigned short port, sf::Time timeout = sf::Time::Zero);
	void disconnect();

	void send(sf::Packet& packet);
	bool receive(sf::Packet& packet);

	TcpConnection();
	TcpConnection(std::unique_ptr<sf::TcpSocket> socket);
	~TcpConnection();
};