#include "Player.h"

sf::Packet Player::recieveMessage()
{
	sf::Packet packet;
	sf::Socket::Status status;
	status = m_socket.receive(packet);
	if (status != sf::Socket::Done)
	{
		std::cout << "Error recieving package" << std::endl;
		return sf::Packet();
	}
	return packet;
}

Player::Player()
{

}

Player::~Player()
{

}