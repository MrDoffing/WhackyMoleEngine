#pragma once
#include <SFML/Network.hpp>
#include "NetworkUtility.h"
#include "ThreadPool.h"
#include "pch.h"

class Client {
private:
	//Private stuff
	sf::TcpSocket m_socket;

	//Are we connected to a server?
	bool m_connected;

	//Recieved packets
	std::deque<sf::Packet> receivedPackets;

	//chat window text
	std::string m_chatText;

	//Handle the incoming package
	void handlePackages();

	//Send something to the server


	//Receive something from the server
	void receivePackage();

	//Helper function for sending a String to the server
	sf::Socket::Status sendString(std::string str);

public:
	//Public stuff
	Client();
	~Client();

	void run();

	//Imgui stuff
	void imguiProperties();
};