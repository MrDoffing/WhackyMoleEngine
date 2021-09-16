#include "pch.h"
#include "Client.h"

Client::Client()
{
	std::cout << "Client initialised" << std::endl;
}

Client::~Client()
{
}

void Client::run()
{

	bool connected = false;

	while (!connected)
	{
		sf::Socket::Status status = m_socket.connect("192.168.0.14", 27020);
		if (status != sf::Socket::Done) {
			std::cout << "Error connecting to server" << std::endl;
		}
		else {
			connected = true;
		}
	}
	std::cout << "Connected to server" << std::endl;
}

//Laptop 14
//Desktop 25