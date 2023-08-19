#include "pch.h"
#include "UdpConnection.h"

void UdpConnection::receiveMessages()
{
	bool active = true;
	while (isConnected() && active)
	{
		ProtocolMessage message;
		sf::Socket::Status status = m_socket.receive(message.packet, message.ipAddress, message.port);
		switch (status)
		{
		case sf::Socket::Done: {
			std::list<ProtocolMessage>& queue = m_receivedPacketQueue.lock();
			queue.push_back(std::move(message));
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

void UdpConnection::sendMessages()
{
	bool active = true;
	while (isConnected() && active)
	{
		bool receivedPacket = !m_sendPacketQueue.lock().empty();
		m_sendPacketQueue.unlock();
		if (receivedPacket) {
			ProtocolMessage message = m_sendPacketQueue.lock().front();
			m_sendPacketQueue.unlock();
			sf::Socket::Status status = m_socket.send(message.packet, message.ipAddress, message.port);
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

void UdpConnection::joinThreads()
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

const sf::UdpSocket& UdpConnection::getSocket() const
{
	return m_socket;
}

bool UdpConnection::isConnected()
{
	return m_isConnected.get();
}

void UdpConnection::connect(unsigned short port)
{
	if (isConnected())
		return;

	sf::Socket::Status status = m_socket.bind(port);
	if (status == sf::Socket::Error) {
		LOG_WARNING_CODE("Failed binding UDP socket to port "+std::to_string(port), (int)status);
		return;
	}

	m_isConnected.lock() = true;
	m_isConnected.unlock();

	m_receiverThread = std::make_unique<std::thread>(&UdpConnection::receiveMessages, this);
	m_senderThread = std::make_unique<std::thread>(&UdpConnection::sendMessages, this);
}

void UdpConnection::disconnect()
{
	m_isConnected.lock() = false; // disconnect, will end sender and receiver threads if not blocked
	m_isConnected.unlock();
	m_socket.unbind(); // will give disconnect message if threads are blocked
	joinThreads();
}

void UdpConnection::send(sf::Packet& packet, sf::IpAddress ipAddress, unsigned short port)
{
	m_sendPacketQueue.lock().push(ProtocolMessage{ipAddress, port, std::move(packet)});
	m_sendPacketQueue.unlock();
}

bool UdpConnection::receive(ProtocolMessage& packet)
{
	bool received = false;
	std::list<ProtocolMessage>& queue = m_receivedPacketQueue.lock();
	if (!queue.empty()) {
		packet = std::move(queue.front());
		queue.pop_front();
		received = true;
	}
	m_receivedPacketQueue.unlock();
	return received;
}

bool UdpConnection::receive(sf::Packet& packet, sf::IpAddress ipAddress, unsigned short port)
{
	bool received = false;
	std::list<ProtocolMessage>& queue = m_receivedPacketQueue.lock();
	for (auto it = queue.begin(); it != queue.end(); it++)
	{
		if (it->ipAddress == ipAddress && it->port == port) {
			packet = std::move(it->packet);
			queue.erase(it);
			received = true;
			break;
		}
	}
	m_receivedPacketQueue.unlock();
	return received;
}

UdpConnection::UdpConnection()
{
	m_socket.setBlocking(true);
}

UdpConnection::~UdpConnection()
{
	disconnect();
}