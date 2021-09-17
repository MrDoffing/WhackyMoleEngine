#pragma once
#include <SFML/Network.hpp>

class Client {
private:
	//Private stuff
	sf::TcpSocket m_socket;

	//Are we connected to a server?
	bool m_connected;
public:
	//Public stuff
	Client();
	~Client();

	void run();
};