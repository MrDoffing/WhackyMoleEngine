#include "pch.h"
#include "Client.h"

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
		sf::Socket::Status status = m_socket.connect("79.138.39.73", 25565);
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
		std::string tempString;

		std::cout << "Enter a message for the server:" << std::endl;
		std::cin >> tempString;

		sf::Packet packet;
		packet << tempString.c_str();

		m_socket.send(packet);
	}

}

//Laptop 14
//Desktop 25