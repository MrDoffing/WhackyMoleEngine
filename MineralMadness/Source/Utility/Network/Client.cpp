#include "pch.h"
#include "Client.h"

#include <iostream>
#include <sstream>
#include <string>

std::string Client::userInput(std::istream& ins)
{
	std::string s;
	ins.clear();
	std::getline(ins, s);
	s.erase(s.find_last_not_of(" \t\r\n\f\v") + 1);
	return s;
}

Client::Client()
{
	m_connected = false;
	std::cout << "Client initialised" << std::endl;
}

Client::~Client()
{
}

void Client::run()
{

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
		}
	}
	while (m_connected)
	{
		std::string tempString = "Hello server!";

		sf::Packet packet;
		packet << tempString.c_str();

		sf::Socket::Status sendingStatus;

		sendingStatus = m_socket.send(packet);
		if (sendingStatus != sf::Socket::Status::Done)
		{
			std::cout << "Error sending package" << std::endl;
		}
		else
		{
			sf::Socket::Status answered = sf::Socket::Status::NotReady;
			while (answered != sf::Socket::Status::Done)
			{
				answered = m_socket.receive(packet);
			}

			if (packet >> tempString)
			{
				std::cout << tempString.c_str() << std::endl;
			}
			else {
				std::cout << "Error receiving package" << std::endl;
			}
			m_connected = true;
			std::this_thread::sleep_for(std::chrono::seconds(2));
		}
	}
}

//Laptop 14
//Desktop 25