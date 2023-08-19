#pragma once
#include "NetworkUtility.h"
#include "ClientConnection.h"

class GameClientConnection
{
private:
	std::shared_ptr<ClientConnection> m_connection;

	//std::shared_ptr<sf::TcpSocket> m_receiverSocket;
	//std::shared_ptr<sf::TcpSocket> m_senderSocket;
	//int m_clientId = -1;
	std::string m_name;

	int m_connectedLobbyId = -1; // lobby reference (can only be in one lobby at the time)
	GroupId m_connectedGroupId = -1; // group reference (can only be in one group at the time)

	//sf::IpAddress m_ip;
	//unsigned short m_port = -1;
	//bool m_udpActive = true;

	//std::shared_ptr<std::thread> m_receiverThread; // receive packets thread
	//bool m_connected = false;

	////Queue with packets to send
	//std::shared_ptr<std::queue<sf::Packet>> m_outGoingQueue;
	//std::shared_ptr<std::mutex> m_outGoingMutex;
	//std::shared_ptr<std::thread> m_senderThread;
	//std::shared_ptr<bool> m_senderThreadAlive;

	////Thread management
	//std::shared_ptr<std::condition_variable> m_fence;
	//std::mutex m_workMutex;

private:
	//void sendMessageForThread();

public:
	std::shared_ptr<ClientConnection>& getConnection();
	ClientId getId() const;
	void setName(std::string name);
	std::string getName() const;
	std::wstring getWideName() const;

	void setConnectedGroupId(GroupId gid);
	GroupId getConnectedGroupId() const;

	void setConnectedLobbyId(int lobbyId);
	int getConnectedLobbyId() const;

	//void setId(int id);
	//int getId() const;

	//void setIpAndPort(sf::IpAddress ip, unsigned short port);
	//void setFence(std::shared_ptr<std::condition_variable> fence);
	//void setUDPState(bool active);
	//void setReceiverThread(std::shared_ptr<std::thread> thread);

	//std::shared_ptr<sf::TcpSocket> getReceiverSocket() const;
	//std::shared_ptr<sf::TcpSocket> getSenderSocket() const;
	//sf::IpAddress getIp() const;
	//unsigned short getPort() const;
	//bool isUDPActive() const;
	//bool isConnected() const;

	//void sendPacket(sf::Packet packet);
	//sf::socket::status receivepacket(sf::packet& packet);

	//void startSenderThread();

	//void connect(int id, std::shared_ptr<sf::TcpSocket> senderSocket, std::shared_ptr<sf::TcpSocket> receiverSocket);
	//void disconnect();
	//void disableConnection();

	GameClientConnection(std::shared_ptr<ClientConnection> connection);
	~GameClientConnection();
};

class Spectator
{
private:
	std::shared_ptr<GameClientConnection> m_client;

public:
	std::shared_ptr<GameClientConnection> getClient() const { return m_client; }

	Spectator(std::shared_ptr<GameClientConnection> client) : m_client(client) {}
};
