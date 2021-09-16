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
		sf::Socket::Status status = m_socket.connect("79.138.39.73", 25565);
		if (status != sf::Socket::Done) {
			std::cout << "Error connecting to server: " << status << std::endl;
		}
		else {
			connected = true;
			std::string msg = "Hello Albin";
			sf::Packet pack;
			pack << msg;

			m_socket.send(pack);
		}
	}
	std::cout << "Connected to server" << std::endl;
}

//Laptop 14
//Desktop 25