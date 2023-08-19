#include "pch.h"
#include "TcpConnection.h"

void TcpConnection::receiveMessages()
{
	bool active = true;
	while (isConnected() && active)
	{
		sf::Packet packet;
		sf::Socket::Status status = m_socket->receive(packet);
		switch (status)
		{
		case sf::Socket::Done: {
			std::queue<sf::Packet>& queue = m_receivedPacketQueue.lock();
			queue.push(std::move(packet));
			m_receivedPacketQueue.unlock();
			break;
		}
		case sf::Socket::NotReady:
			break;
		case sf::Socket::Partial:
			break;
		case sf::Socket::Disconnected:
			// passthrough
		case sf::Socket::Error:
			// end thread
			active = false;
			m_isConnected.lock() = false;
			m_isConnected.unlock();
			break;
		default:
			break;
		}
	}
}

void TcpConnection::sendMessages()
{
	bool active = true;
	while (isConnected() && active)
	{
		bool receivedPacket = !m_sendPacketQueue.lock().empty();
		m_sendPacketQueue.unlock();
		if (receivedPacket) {
			sf::Packet packet = m_sendPacketQueue.lock().front();
			m_sendPacketQueue.unlock();
			sf::Socket::Status status = m_socket->send(packet);
			switch (status)
			{
			case sf::Socket::Done:
				m_sendPacketQueue.lock().pop();
				m_sendPacketQueue.unlock();
				break;
			case sf::Socket::NotReady:
				break;
			case sf::Socket::Partial:
				break;
			case sf::Socket::Disconnected:
				// passthrough
			case sf::Socket::Error:
				// end thread
				active = false;
				m_isConnected.lock() = false;
				m_isConnected.unlock();
				break;
			default:
				break;
			}
		}
	}
}

void TcpConnection::joinThreads()
{
	if (m_receiverThread.get()) {
		m_receiverThread->join();
		m_receiverThread.reset();
	}
	if (m_senderThread.get()) {
		m_senderThread->join();
		m_senderThread.reset();
	}
}

void TcpConnection::connect()
{
	if (m_socket.get() == nullptr)
		return;

	m_socket->setBlocking(true);

	m_isConnected.lock() = true;
	m_isConnected.unlock();

	m_receiverThread = std::make_unique<std::thread>(&TcpConnection::receiveMessages, this);
	m_senderThread = std::make_unique<std::thread>(&TcpConnection::sendMessages, this);
}

const std::unique_ptr<sf::TcpSocket>& TcpConnection::getSocket() const
{
	return m_socket;
}

bool TcpConnection::isConnected()
{
	return m_isConnected.get();
}

void TcpConnection::connect(sf::IpAddress ipAddress, unsigned short port, sf::Time timeout)
{
	if (isConnected())
		return;

	m_socket = std::make_unique<sf::TcpSocket>();
	m_socket->setBlocking(true);
	sf::Socket::Status status = m_socket->connect(ipAddress, port, timeout);
	if (status == sf::Socket::Error) {
		LOG_WARNING_CODE("Failed connecting to ipAddress: " + ipAddress.toString() + " and port: " + std::to_string(port), (int)status);
		return;
	}

	m_isConnected.lock() = true;
	m_isConnected.unlock();

	m_receiverThread = std::make_unique<std::thread>(&TcpConnection::receiveMessages, this);
	m_senderThread = std::make_unique<std::thread>(&TcpConnection::sendMessages, this);
}

void TcpConnection::disconnect()
{
	m_isConnected.lock() = false; // disconnect, will end sender and receiver threads if not blocked
	m_isConnected.unlock();
	if (m_socket.get())
		m_socket->disconnect(); // will give disconnect message if threads are blocked
	joinThreads();
}

void TcpConnection::send(sf::Packet& packet)
{
	m_sendPacketQueue.lock().push(std::move(packet));
	m_sendPacketQueue.unlock();
}

bool TcpConnection::receive(sf::Packet& packet)
{
	bool received = false;
	std::queue<sf::Packet>& queue = m_receivedPacketQueue.lock();
	if (!queue.empty()) {
		packet = std::move(queue.front());
		queue.pop();
		received = true;
	}
	m_receivedPacketQueue.unlock();
	return received;
}

TcpConnection::TcpConnection()
{
}

TcpConnection::TcpConnection(std::unique_ptr<sf::TcpSocket> socket) : m_socket(std::move(socket))
{
	connect();
}

TcpConnection::~TcpConnection()
{
	disconnect();
}