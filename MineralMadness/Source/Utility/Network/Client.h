#pragma once
#include <SFML/Network.hpp>
#include "pch.h"
#include "ThreadPool.h"

class Client {
private:
	//Private stuff
	sf::TcpSocket m_socket;

	//Are we connected to a server?
	bool m_connected;

	//Recieved packets
	std::deque<sf::Packet> receivedPackets;

	//Handle the incoming package
	void handlePackages();

	//Send something to the server


	//Receive something from the server
	void receivePackage();

public:
	//Public stuff
	Client();
	~Client();

	void run();
};