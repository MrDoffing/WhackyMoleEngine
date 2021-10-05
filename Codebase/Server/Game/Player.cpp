#include "pch.h"
#include "Player.h"

sf::Packet Player::recieveMessage()
{
	sf::Packet packet;
	sf::Socket::Status status;
	status = m_socket->receive(packet);
	if (status != sf::Socket::Done)
	{
		std::cout << "Error recieving package" << std::endl;
		return sf::Packet();
	}
	return packet;
}

Player::Player()
{
	m_clientId = 0;
	m_name = "NO NAME";
	m_ready = false;
	m_color = float3(1, 0, 0);
}

Player::Player(std::shared_ptr<sf::TcpSocket> socket, std::string name, int id)
{
	m_socket = socket;
	m_name = name;
	m_clientId = id;
	m_ready = false;
}

Player::~Player()
{

}

void Player::SetSocket(std::shared_ptr<sf::TcpSocket> s)
{
	m_socket = s;
}

void Player::SetName(std::string n)
{
	m_name = n;
}

void Player::SetId(int id)
{
	m_clientId = id;
}

void Player::SetReadyStatus(bool status)
{
	m_ready = status;
}

std::shared_ptr<sf::TcpSocket> Player::GetSocket() const
{
	return m_socket;
}

std::string Player::GetName() const
{
	return m_name;
}

int Player::GetId() const
{
	return m_clientId;
}

float3 Player::GetPos() const
{
	return m_pos;
}

float3 Player::GetRot() const
{
	return m_rot;
}

float3 Player::GetDir() const
{
	return m_dir;
}

void Player::SetPos(float3 pos)
{
	m_dir = pos - m_pos;
	m_pos = pos;
}

void Player::SetRot(float3 rot)
{
	m_rot = rot;
}

void Player::SetColor(std::string c)
{
	if (c.size() == 6)
	{
		float r = std::stof(c.substr(0, 1)) / 100;
		float g = std::stof(c.substr(2, 3)) / 100;
		float b = std::stof(c.substr(4, 5)) / 100;

		m_color = float3(r, g, b);
	}
}

float3 Player::GetColor() const
{
	return m_color;
}

void Player::setPing(double ping)
{
	m_waitingForPingResponse = false;
	m_ping = ping;
}

void Player::setPingSendTime(std::chrono::time_point<std::chrono::steady_clock> sendTime)
{
	if (!m_waitingForPingResponse)
	{
		m_sendTime = sendTime;
		m_waitingForPingResponse = true;
	}
}

double Player::getPing() const
{
	return m_ping;
}

std::chrono::time_point<std::chrono::steady_clock> Player::getPingSendTime() const
{
	return m_sendTime;
}
