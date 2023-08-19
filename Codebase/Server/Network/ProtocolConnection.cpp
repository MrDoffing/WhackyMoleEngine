#include "pch.h"
#include "ProtocolConnection.h"

//void DataConnection::receiveMessages()
//{
//	bool active = true;
//	while (isConnected() && active)
//	{
//		sf::Packet packet;
//		sf::Socket::Status status = socketReceive(packet);
//		switch (status)
//		{
//		case sf::Socket::Done: {
//			std::queue<sf::Packet>& queue = m_receivedPacketQueue.lock();
//			queue.push(std::move(packet));
//			m_receivedPacketQueue.unlock();
//			break;
//		}
//		case sf::Socket::NotReady:
//			break;
//		case sf::Socket::Partial:
//			break;
//		case sf::Socket::Disconnected:
//			// passthrough
//		case sf::Socket::Error:
//			// end thread
//			active = false;
//			m_isConnected.lock() = false;
//			m_isConnected.unlock();
//			break;
//		default:
//			break;
//		}
//	}
//}
//
//void DataConnection::sendMessages()
//{
//	bool active = true;
//	while (isConnected() && active)
//	{
//		bool receivedPacket = !m_sendPacketQueue.lock().empty();
//		m_sendPacketQueue.unlock();
//		if (receivedPacket) {
//			sf::Packet packet = m_sendPacketQueue.lock().front();
//			m_sendPacketQueue.unlock();
//			sf::Socket::Status status = socketSend(packet);
//			switch (status)
//			{
//			case sf::Socket::Done:
//				m_sendPacketQueue.lock().pop();
//				m_sendPacketQueue.unlock();
//				break;
//			case sf::Socket::NotReady:
//				break;
//			case sf::Socket::Partial:
//				break;
//			case sf::Socket::Disconnected:
//				// passthrough
//			case sf::Socket::Error:
//				// end thread
//				active = false;
//				m_isConnected.lock() = false;
//				m_isConnected.unlock();
//				break;
//			default:
//				break;
//			}
//		}
//	}
//}
//
//void DataConnection::joinThreads()
//{
//	if (m_receiverThread.get()) {
//		m_receiverThread->join();
//		m_receiverThread.reset();
//	}
//	if (m_senderThread.get()) {
//		m_senderThread->join();
//		m_senderThread.reset();
//	}
//}
//
//bool DataConnection::isConnected()
//{
//	return m_isConnected.get();
//}
//
//void DataConnection::connect(sf::Socket* socket)
//{
//	if (m_socket != nullptr || socket == nullptr)
//		return;
//	m_socket = socket;
//	m_socket->setBlocking(true);
//
//	m_isConnected.lock() = true;
//	m_isConnected.unlock();
//
//	m_receiverThread = std::make_unique<std::thread>(&DataConnection::receiveMessages, this);
//	m_senderThread = std::make_unique<std::thread>(&DataConnection::sendMessages, this);
//}
//
//void DataConnection::disconnect()
//{
//	m_isConnected.lock() = false; // disconnect, will end sender and receiver threads if not blocked
//	m_isConnected.unlock();
//	socketDisconnect(); // will give disconnect message if threads are blocked
//	joinThreads();
//}
//
//void DataConnection::send(const sf::Packet& packet)
//{
//	m_sendPacketQueue.lock().push(packet);
//	m_sendPacketQueue.unlock();
//}
//
//bool DataConnection::receive(sf::Packet& packet)
//{
//	bool received = false;
//	std::queue<sf::Packet>& queue = m_receivedPacketQueue.lock();
//	if (!queue.empty()) {
//		packet = std::move(queue.front());
//		queue.pop();
//		received = true;
//	}
//	m_receivedPacketQueue.unlock();
//	return received;
//}
//
//DataConnection::DataConnection(sf::Socket* socket)
//{
//	connect(socket);
//}
//
//DataConnection::~DataConnection()
//{
//	// cannot call disconnect here as socket memory is already deleted.
//}

//sf::Socket::Status TcpConnection::socketSend(sf::Packet& packet)
//{
//	return m_socket->send(packet);
//}
//
//sf::Socket::Status TcpConnection::socketReceive(sf::Packet& packet)
//{
//	return m_socket->receive(packet);
//}
//
//void TcpConnection::socketDisconnect()
//{
//	if (m_socket.get())
//		m_socket->disconnect();
//}
//
//bool TcpConnection::connect(sf::IpAddress ipAddress, unsigned short port, sf::Time timeout)
//{
//	if (isConnected())
//		return false;
//
//	m_socket = std::make_unique<sf::TcpSocket>();
//	m_socket->setBlocking(true);
//	sf::Socket::Status status = m_socket->connect(ipAddress, port, timeout);
//	bool successfull = (status == sf::Socket::Done);
//	if (successfull) {
//		DataConnection::connect(m_socket.get());
//	}
//	return successfull;
//}
//
//TcpConnection::TcpConnection()
//{
//}
//
//TcpConnection::TcpConnection(std::unique_ptr<sf::TcpSocket> socket) : DataConnection(socket.get()), m_socket(std::move(socket))
//{
//
//}
//
//TcpConnection::~TcpConnection()
//{
//	DataConnection::disconnect();
//}
//
//sf::Socket::Status UdpConnection::socketSend(sf::Packet& packet)
//{
//	return m_socket->send(packet, m_ipAddress, m_port);
//}
//
//sf::Socket::Status UdpConnection::socketReceive(sf::Packet& packet)
//{
//	sf::IpAddress ipAddress;
//	unsigned short port;
//	sf::Socket::Status status = m_socket->receive(packet, ipAddress, port);
//	bool isSender = (m_ipAddress == ipAddress && m_port == port);
//	switch (status)
//	{
//	case sf::Socket::Done:
//		if (!isSender)
//			status = sf::Socket::NotReady; // message received from unknown sender, ignore message
//		break;
//	case sf::Socket::NotReady:
//		break;
//	case sf::Socket::Partial:
//		break;
//	case sf::Socket::Disconnected:
//		break;
//	case sf::Socket::Error:
//		break;
//	default:
//		break;
//	}
//	return status;
//}
//
//void UdpConnection::socketDisconnect()
//{
//	m_socket->unbind();
//}
//
//bool UdpConnection::connect(sf::IpAddress ipAddress, unsigned short port)
//{
//	if (isConnected())
//		return false;
//
//	m_socket = std::make_unique<sf::UdpSocket>();
//	sf::Socket::Status status = m_socket->bind(sf::UdpSocket::AnyPort, ipAddress);
//	unsigned short lp = m_socket->getLocalPort();
//	bool successfull = (status == sf::Socket::Done);
//	if (successfull) {
//		DataConnection::connect(m_socket.get());
//		m_ipAddress = ipAddress;
//		m_port = port;
//	}
//	return successfull;
//}
//
//UdpConnection::UdpConnection()
//{
//}
//
//UdpConnection::UdpConnection(std::unique_ptr<sf::UdpSocket> socket, sf::IpAddress ipAddress, unsigned short port) : DataConnection(socket.get()), m_socket(std::move(socket)), m_ipAddress(ipAddress), m_port(port)
//{
//
//}
//
//UdpConnection::~UdpConnection()
//{
//	DataConnection::disconnect();
//}
