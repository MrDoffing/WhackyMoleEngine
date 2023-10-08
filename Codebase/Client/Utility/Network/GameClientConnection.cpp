#include "pch.h"
#include "GameClientConnection.h"

//void GameClientConnection::sendMessageForThread()
//{
//#if DEV_MODE
//	std::cout << "Thread(" << std::hex << std::this_thread::get_id() << std::dec << ") sending clientId " << m_clientId << std::endl;
//#endif
//	Timer loopTimer;
//	while (*m_senderThreadAlive)
//	{
//
//		while (m_connected && m_outGoingQueue->size() > 0)
//		{
//
//			sf::Socket::Status status = m_senderSocket->send(m_outGoingQueue->front());
//
//			switch (status)
//			{
//			case sf::Socket::Done:
//				m_outGoingMutex->lock();
//				m_outGoingQueue->pop();
//				m_outGoingMutex->unlock();
//				break;
//			case sf::Socket::NotReady:
//				break;
//			case sf::Socket::Partial:
//				while (status == sf::Socket::Partial)
//				{
//					status = m_senderSocket->send(m_outGoingQueue->front());
//				}
//				switch (status)
//				{
//				case sf::Socket::Done:
//					m_outGoingMutex->lock();
//					m_outGoingQueue->pop();
//					m_outGoingMutex->unlock();
//					break;
//				case sf::Socket::NotReady:
//					break;
//				case sf::Socket::Disconnected:
//					std::cout << "Client " << m_clientId << " disconnected while sending messages" << std::endl;
//					m_connected = false;
//					break;
//				case sf::Socket::Error:
//					break;
//				default:
//					break;
//				}
//				break;
//			case sf::Socket::Disconnected:
//				std::cout << "Client " << m_clientId << " disconnected while sending messages" << std::endl;
//				m_connected = false;
//				break;
//			case sf::Socket::Error:
//				break;
//			default:
//				break;
//			}
//		}
//		{
//			//Lock that unlocks when falling out of scope (Might be super heavy to run)
//			std::unique_lock<std::mutex> lock(m_workMutex);
//			m_fence->wait(lock, [this] {return m_outGoingQueue->size() > 0 || !*m_senderThreadAlive; });
//		}
//
//	}
//}

std::shared_ptr<ClientConnection>& GameClientConnection::getConnection()
{
	return m_connection;
}

ClientId GameClientConnection::getId() const
{
	return m_connection->getId();
}

void GameClientConnection::setName(std::string name)
{
	m_name = name;
}

//void GameClientConnection::setId(int id)
//{
//	m_clientId = id;
//}

void GameClientConnection::setConnectedGroupId(GroupId gid)
{
	m_connectedGroupId = gid;
}

GroupId GameClientConnection::getConnectedGroupId() const
{
	return m_connectedGroupId;
}

void GameClientConnection::setConnectedLobbyId(int lobbyId)
{
	m_connectedLobbyId = lobbyId;
}

int GameClientConnection::getConnectedLobbyId() const
{
	return m_connectedLobbyId;
}
//
//void GameClientConnection::setIpAndPort(sf::IpAddress ip, unsigned short port)
//{
//	m_ip = ip;
//	m_port = port;
//}
//
//void GameClientConnection::setFence(std::shared_ptr<std::condition_variable> fence)
//{
//	m_fence = fence;
//}
//
//void GameClientConnection::setUDPState(bool active)
//{
//	m_udpActive = active;
//}
//
//void GameClientConnection::setReceiverThread(std::shared_ptr<std::thread> thread)
//{
//	m_receiverThread = thread;
//}
//
//std::shared_ptr<sf::TcpSocket> GameClientConnection::getReceiverSocket() const
//{
//	return m_receiverSocket;
//}
//
//std::shared_ptr<sf::TcpSocket> GameClientConnection::getSenderSocket() const
//{
//	return m_senderSocket;
//}

std::string GameClientConnection::getName() const
{
	return m_name;
}

std::wstring GameClientConnection::getWideName() const
{
	std::wstring name(m_name.begin(), m_name.end());
	return name;
}
//
//int GameClientConnection::getId() const
//{
//	return m_clientId;
//}
//
//sf::IpAddress GameClientConnection::getIp() const
//{
//	return m_ip;
//}
//
//unsigned short GameClientConnection::getPort() const
//{
//	return m_port;
//}
//
//bool GameClientConnection::isUDPActive() const
//{
//	return m_udpActive;
//}
//
//bool GameClientConnection::isConnected() const
//{
//	return m_connected;
//}
//
//void GameClientConnection::sendPacket(sf::Packet packet)
//{
//	m_outGoingMutex->lock();
//	m_outGoingQueue->push(packet);
//	m_outGoingMutex->unlock();
//	m_fence->notify_all();
//}
//
//sf::Socket::Status GameClientConnection::receivePacket(sf::Packet& packet)
//{
//	return m_receiverSocket->receive(packet);
//}
//
//void GameClientConnection::startSenderThread()
//{
//	m_senderThread = std::make_shared<std::thread>(&GameClientConnection::sendMessageForThread, this);
//}
//
//void GameClientConnection::connect(int id, std::shared_ptr<sf::TcpSocket> senderSocket, std::shared_ptr<sf::TcpSocket> receiverSocket)
//{
//	m_clientId = id;
//	m_senderSocket = senderSocket;
//	m_receiverSocket = receiverSocket;
//	m_connected = true;
//}
//
//void GameClientConnection::disconnect()
//{
//	m_connected = false;
//	*m_senderThreadAlive = false;
//	m_fence->notify_all();
//	m_receiverThread->join();
//	m_receiverThread.reset();
//	m_senderThread->join();
//	m_senderThread.reset();
//	m_senderSocket->disconnect();
//	m_receiverSocket->disconnect();
//}

//void GameClientConnection::disableConnection()
//{
//	m_connected = false;
//}

GameClientConnection::GameClientConnection(std::shared_ptr<ClientConnection> connection) : m_connection(connection)
{
	//m_outGoingQueue = std::make_shared<std::queue<sf::Packet>>();
	//m_outGoingMutex = std::make_shared<std::mutex>();
	//m_senderThreadAlive = std::make_shared<bool>(true);
	//m_fence = std::make_shared<std::condition_variable>();
}

GameClientConnection::~GameClientConnection()
{
	//*m_senderThreadAlive = false;
	//m_fence->notify_all();
}
