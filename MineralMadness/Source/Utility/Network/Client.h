#pragma once
#include <SFML/Network.hpp>

class Client {
private:
	//Private stuff
	sf::TcpSocket m_socket;

	//Are we connected to a server?
	bool m_connected;

	//Tesing purpose remove me
	std::string userInput(std::istream& ins);

public:
	//Public stuff
	Client();
	~Client();

	void run();
};