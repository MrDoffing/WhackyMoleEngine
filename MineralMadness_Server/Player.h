#pragma once
#include <SFML/Network.hpp>
#include <iostream>

#include "Transform.h"

/*
Takes input from the client and move the character serverside.
Collision checks.

*/

class Player
{
private:
	std::string m_name;
	std::shared_ptr<sf::TcpSocket> m_socket;
	int m_clientId;

	std::shared_ptr<Transform> m_transform;
public:
	sf::Packet recieveMessage();

	Player();
	~Player();

	void SetSocket(std::shared_ptr<sf::TcpSocket> s);
	void SetName(std::string n);
};
