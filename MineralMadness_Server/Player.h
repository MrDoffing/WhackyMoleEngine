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
	//General variables
	std::string m_name;
	std::shared_ptr<sf::TcpSocket> m_socket;
	int m_clientId;
	bool m_ready; //Used for ready check in lobby before game start.

	std::shared_ptr<Transform> m_transform;
public:
	//Constructor
	Player();
	Player(std::shared_ptr<sf::TcpSocket> socket, std::string name);
	//Destructor
	~Player();

	//Networking
	sf::Packet recieveMessage();

	//Get-Set functions
	void SetSocket(std::shared_ptr<sf::TcpSocket> socket);
	void SetName(std::string name);
	void SetId(int id);
	void SetReadyStatus(bool status);
	std::shared_ptr<sf::TcpSocket> GetSocket() const;
	std::string GetName() const;
	int GetId() const;
};
