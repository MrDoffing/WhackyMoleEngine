#include "pch.h"
#include "Player.h"

Player::Player()
{
	m_clientId = 0;
	m_name = "NO NAME";
	m_ready = false;
	m_bombs = std::make_shared<std::vector<BombData>>();
}

Player::Player(std::shared_ptr<sf::TcpSocket> socket, std::string name, int id)
{
	m_socket = socket;
	m_name = name;
	m_clientId = id;
	m_ready = false;
	m_bombs = std::make_shared<std::vector<BombData>>();
}

Player::~Player()
{

}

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

void Player::takeDamage(float dmg)
{
	m_health -= dmg;

	if (m_health < 0)
	{
		m_health = 0;
	}
	else if (m_health > m_maxHealth)
	{
		m_health = m_maxHealth;
	}
}

void Player::addScoreToInventory(int score)
{
	m_scoreInventory += score;

	if (m_scoreInventory < 0)
	{
		m_scoreInventory = 0;
	}
}

void Player::addScoreToBank()
{
	m_scoreBank += m_scoreInventory;
	m_scoreInventory = 0;
}

void Player::clear()
{
	m_scoreInventory = 0;
	m_health = 100;
}

void Player::setSocket(std::shared_ptr<sf::TcpSocket> s)
{
	m_socket = s;
}

void Player::setName(std::string n)
{
	m_name = n;
}

void Player::setId(int id)
{
	m_clientId = id;
}

void Player::setReadyStatus(bool status)
{
	m_ready = status;
}

void Player::setLoaded(bool status)
{
	m_loaded = status;
}

std::shared_ptr<sf::TcpSocket> Player::getSocket() const
{
	return m_socket;
}

std::string Player::getName() const
{
	return m_name;
}

std::wstring Player::getWideName() const
{
	std::wstring name(m_name.begin(), m_name.end());
	return name;
}

int Player::getId() const
{
	return m_clientId;
}
bool Player::getReadyStatus() const
{
	return m_ready;
}

bool Player::getLoaded() const
{
	return m_loaded;
}

float3 Player::getPos() const
{
	return m_pos;
}

float3 Player::getRot() const
{
	return m_rot;
}

float3 Player::getDir() const
{
	return m_dir;
}

void Player::setPos(float3 pos)
{
	m_dir = pos - m_pos;
	m_pos = pos;
}

void Player::setRot(float3 rot)
{
	m_rot = rot;
}

void Player::setColor(std::string c)
{
	if (c.size() == 6)
	{
		float r = std::stof(c.substr(0, 2)) / 100;
		float g = std::stof(c.substr(2, 2)) / 100;
		float b = std::stof(c.substr(4, 2)) / 100;

		m_color = float3(r, g, b);
	}
}

float3 Player::getColor() const
{
	return m_color;
}

void Player::setPing(double ping)
{
	m_waitingForPingResponse = false;
	m_ping = ping;
}

void Player::setDig(bool state)
{
	m_digging = state;
}

void Player::startGrapple(bool state, float3 pos, float3 dir)
{
	m_grapplingData.startGrapple = state;
	m_grapplingData.grapplePos = pos;
	m_grapplingData.grappleDir = dir;
	
}

void Player::stopGrapple(bool state)
{
	m_grapplingData.stopGrapple = state;
}

void Player::setPingSendTime(std::chrono::time_point<std::chrono::steady_clock> sendTime)
{
	if (!m_waitingForPingResponse)
	{
		m_sendTime = sendTime;
		m_waitingForPingResponse = true;
	}
}

void Player::setIpAndPort(sf::IpAddress ip, unsigned short port)
{
	m_ip = ip;
	m_port = port;
}

double Player::getPing() const
{
	return m_ping;
}

bool Player::getDig() const
{
	return m_digging;
}

GrappleData Player::getGrappleData() const
{
	return m_grapplingData;
}

float Player::getHealth() const
{
	return m_health;
}

int Player::getScoreInInventory() const
{
	return m_scoreInventory;
}

int Player::getScoreInBank() const
{
	return m_scoreBank;
}

int Player::getScoreTotal() const
{
	return m_scoreInventory + m_scoreBank;
}

sf::IpAddress Player::getIp() const
{
	return m_ip;
}

unsigned short Player::getPort() const
{
	return m_port;
}

std::chrono::time_point<std::chrono::steady_clock> Player::getPingSendTime() const
{
	return m_sendTime;
}

std::shared_ptr<std::vector<BombData>> Player::getBombs() const
{
	return m_bombs;
}

void Player::handleBombs(std::vector<BombData> bd)
{
	for (int i = 0; i < bd.size(); i++)
	{
		std::cout << "!";
		BombData element = bd.at(i);

		int index = -1;

		for (int j = 0; j < m_bombs->size(); j++)
		{
			if (element.bombId == m_bombs->at(j).bombId)
			{
				index = j;
				break;
			}
		}

		if (index != -1)
		{
			if (m_bombs->at(index).exploded)
			{
				m_bombs->erase(m_bombs->begin() + index);
			}
			else
			{
				m_bombs->at(index).bombId = element.bombId;
				m_bombs->at(index).ownerId = element.ownerId;
				m_bombs->at(index).position = element.position;
				m_bombs->at(index).rotation = element.rotation;
				m_bombs->at(index).exploded = element.exploded;
			}
		}
		else
		{
			BombData temp;
			temp.bombId = element.bombId;
			temp.ownerId = element.ownerId;
			temp.position = element.position;
			temp.rotation = element.rotation;
			temp.exploded = element.exploded;

			m_bombs->push_back(temp);
		}
	}
}
