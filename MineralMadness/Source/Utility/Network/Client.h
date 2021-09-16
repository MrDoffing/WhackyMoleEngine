#pragma once
#include <SFML/Network.hpp>

class Client {
private:
	//Private stuff
	sf::TcpSocket m_socket;
public:
	//Public stuff
	Client();
	~Client();

	void run();
};