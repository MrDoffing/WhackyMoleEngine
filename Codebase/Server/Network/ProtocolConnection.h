#pragma once

#define NETWORK_PORT 25565

// Identifier for clients.
// Not used in this file but other classes which includes this file needs it.
typedef uint64_t ClientId;

enum class ProtocolMode {
	TCP,
	UDP
};

struct Recipient {
	sf::IpAddress ipAddress;
	unsigned short port = 0;
	Recipient() {};
	Recipient(sf::IpAddress _ipAddress, unsigned short _port) : ipAddress(_ipAddress), port(_port) {};
};

struct ProtocolMessage {
	sf::IpAddress ipAddress;
	unsigned short port = 0;
	sf::Packet packet;
};

//class MessageCom {
//private:
//
//public:
//	static sf::Packet createMessage(int id) {
//		return sf::Packet() << id;
//	}
//	virtual void send(sf::Packet& packet, ProtocolMode mode = ProtocolMode::TCP) = 0;
//	void send(int id, ProtocolMode mode = ProtocolMode::TCP) {
//		sf::Packet packet = createMessage(id);
//		send(packet, mode);
//	}
//	template<typename STRUCT>
//	void send(int id, const STRUCT& data, ProtocolMode mode = ProtocolMode::TCP);
//};
//
//template<typename STRUCT>
//inline void MessageCom::send(int id, const STRUCT& data, ProtocolMode mode)
//{
//	sf::Packet packet = createMessage(id);
//	packet << data;
//	send(packet, mode);
//}

//class DataConnection {
//private:
//
//	sf::Socket* m_socket = nullptr;
//	MutexProtected<bool> m_isConnected;
//
//	std::unique_ptr<std::thread> m_receiverThread;
//	MutexProtected<std::queue<sf::Packet>> m_receivedPacketQueue;
//
//	std::unique_ptr<std::thread> m_senderThread;
//	MutexProtected<std::queue<sf::Packet>> m_sendPacketQueue;
//
//private:
//	virtual sf::Socket::Status socketSend(sf::Packet& packet) = 0;
//	virtual sf::Socket::Status socketReceive(sf::Packet& packet) = 0;
//	virtual void socketDisconnect() = 0;
//
//	void receiveMessages();
//	void sendMessages();
//
//	void joinThreads();
//
//protected:
//	void connect(sf::Socket* socket);
//
//public:
//	bool isConnected();
//
//	void disconnect();
//
//	void send(const sf::Packet& packet);
//	bool receive(sf::Packet& packet);
//
//	DataConnection(sf::Socket* socket = nullptr);
//	~DataConnection();
//};

//class TcpConnection : public DataConnection
//{
//private:
//	std::unique_ptr<sf::TcpSocket> m_socket;
//private:
//	sf::Socket::Status socketSend(sf::Packet& packet) override;
//	sf::Socket::Status socketReceive(sf::Packet& packet) override;
//	void socketDisconnect() override;
//public:
//	bool connect(sf::IpAddress ipAddress, unsigned short port, sf::Time timeout = sf::Time::Zero);
//
//	TcpConnection();
//	TcpConnection(std::unique_ptr<sf::TcpSocket> socket);
//	~TcpConnection();
//};

//class UdpConnection : public DataConnection
//{
//private:
//	std::unique_ptr<sf::UdpSocket> m_socket;
//	sf::IpAddress m_ipAddress;
//	unsigned short m_port = 0;
//
//private:
//	sf::Socket::Status socketSend(sf::Packet& packet) override;
//	sf::Socket::Status socketReceive(sf::Packet& packet) override;
//	void socketDisconnect() override;
//
//public:
//	bool connect(sf::IpAddress ipAddress, unsigned short port);
//
//	UdpConnection();
//	UdpConnection(std::unique_ptr<sf::UdpSocket> socket, sf::IpAddress ipAddress, unsigned short port);
//	~UdpConnection();
//};


