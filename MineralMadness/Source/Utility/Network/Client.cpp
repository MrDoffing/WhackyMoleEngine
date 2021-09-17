#include "pch.h"
#include "Client.h"

void Client::handlePackages()
{
	while (receivedPackets.size())
	{
		sf::Packet incomingPacket = receivedPackets.front();

		std::string incomingString;

		incomingPacket >> incomingString;

		if (std::strcmp(incomingString.c_str(), "Hello client!") == 0)
		{
			std::cout << incomingString.c_str() << std::endl;

			std::string outgoingString = "Hello server!";

			sf::Packet outgoingPacket;

			outgoingPacket << outgoingString;

			sf::Socket::Status status = m_socket.send(outgoingPacket);
			if (status != sf::Socket::Status::Done)
			{
				std::cout << "Failed sending packet." << std::endl;
			}
		}
		else if (std::strcmp(incomingString.c_str(), "ping") == 0)
		{
			std::string outgoingString = "pong";

			sf::Packet outgoingPacket;

			outgoingPacket << outgoingString;

			sf::Socket::Status status = m_socket.send(outgoingPacket);

			if (status != sf::Socket::Status::Done)
			{
				std::cout << "Failed sending packet." << std::endl;
			}
			std::cout << "pong" << std::endl;
		}
		else
		{
			std::cout << "Unhandled package" << std::endl;
		}
	receivedPackets.pop_front();
	}
}

void Client::receivePackage()
{
	sf::Packet packet;
	m_socket.receive(packet);

	receivedPackets.push_back(packet);
}

Client::Client()
{
	m_connected = false;
	std::cout << "Client initialised" << std::endl;
}

Client::~Client()
{
	m_socket.disconnect();
}

void Client::run()
{
	ThreadPool* tp = ThreadPool::getInstance();

	while (!m_connected)
	{
		sf::Socket::Status status = m_socket.connect("192.168.0.14", 25565);
		if (status != sf::Socket::Done)
		{
			std::cout << "Error connecting to server: " << status << std::endl;
		}
		else
		{
			m_connected = true;
			std::cout << "Connected to server" << std::endl;
			std::string tempString = "Hello server!";

			sf::Packet packet;
			packet << tempString.c_str();

			sf::Socket::Status sendingStatus;

			sendingStatus = m_socket.send(packet);
			if (sendingStatus != sf::Socket::Status::Done)
			{
				std::cout << "Error sending package" << std::endl;
			}
		}
	}
	while (m_connected)
	{
		tp->queue([this] {
			receivePackage();
			});

		tp->queue([this] {
			handlePackages();
			});

		std::this_thread::sleep_for(std::chrono::seconds(5));

	}
}

//Laptop 14
//Desktop 25