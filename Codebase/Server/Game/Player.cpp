#include "pch.h"
#include "Player.h"

std::shared_ptr<GameClientConnection> Player::getClient() const
{
	return m_client;
}

void Player::handleMineralShards(std::vector<NetShared::MineralDropData> vec)
{
	// Check local minaralshard against stream => Modify/Delete
	for (int i = 0; i < m_mineralShards.size(); i++)
	{
		bool existsInLatestStream = false;
		for (int j = 0; j < vec.size(); j++)
		{
			if (m_mineralShards.at(i).mineralId == vec.at(j).mineralId)
			{
				existsInLatestStream = true;
				m_mineralShards.at(i).position = vec.at(j).position;
				m_mineralShards.at(i).rotation = vec.at(j).rotation;
			}
		}

		if (!existsInLatestStream)
			m_mineralShards.erase(m_mineralShards.begin() + i);
	}

	// Check stream against local => Create if not found
	for (int i = 0; i < vec.size(); i++)
	{
		bool existsOnServer = false;
		for (int j = 0; j < m_mineralShards.size(); j++)
			if (vec.at(i).mineralId == m_mineralShards.at(j).mineralId)
				existsOnServer = true;

		if (!existsOnServer)
			m_mineralShards.push_back(vec.at(i));
	}
}

bool Player::claimMineralShard(int shardId)
{
	bool result = false;

	for (int i = 0; i < m_mineralShards.size(); i++)
	{
		if (m_mineralShards.at(i).mineralId == shardId && !m_mineralShards.at(i).claimed)
		{
			m_mineralShards.at(i).claimed = true;
			result = true;
		}
	}

	return result;
}

Player::Player(std::shared_ptr<GameClientConnection> client) : m_client(client)
{
	m_ready = false;
	m_bombs = std::make_shared<std::vector<NetShared::PlayerBomb>>();
}

//Player::Player()
//{
//	setId(0);
//	setName("NO NAME");
//	m_ready = false;
//	m_bombs = std::make_shared<std::vector<NetShared::PlayerBomb>>();
//}
//
//Player::Player(std::shared_ptr<sf::TcpSocket> receiverSocket, std::shared_ptr<sf::TcpSocket> senderSocket, std::string name, int id)
//{
//	setReceiverSocket(receiverSocket);
//	setSenderSocket(senderSocket);
//	setName(name);
//	setId(id);
//	m_ready = false;
//	m_bombs = std::make_shared<std::vector<NetShared::PlayerBomb>>();
//}
//
//Player::Player(std::shared_ptr<ServerClient> client)
//{
//	setReceiverSocket(client->cReceiverSocket);
//	setSenderSocket(client->cSenderSocket);
//	setName(client->cName);
//	setId(client->clientId);
//	setFence(client->cFence);
//	m_ready = false;
//	m_bombs = std::make_shared<std::vector<NetShared::PlayerBomb>>();
//}

Player::~Player()
{

}

//sf::Packet Player::recieveMessage()
//{
//	sf::Packet packet;
//	sf::Socket::Status status;
//	status = m_receiverSocket->receive(packet);
//	if (status != sf::Socket::Done)
//	{
//		std::cout << "Error recieving package" << std::endl;
//		return sf::Packet();
//	}
//	return packet;
//}

bool Player::takeDamage(float dmg)
{
	if (!m_dead)
	{
		m_health -= dmg;
		if (m_health < 0.f)
			m_dead = true;
	}

	return m_dead;
}

void Player::clampHealth()
{
	if (m_health < 0)
	{
		m_health = 0;
	}
	else if (m_health > m_maxHealth)
	{
		m_health = m_maxHealth;
	}
}

void Player::respawn()
{
	m_dead = false;
	m_health = m_maxHealth;
}

void Player::addScoreToInventory(int score)
{
	m_scoreInventory += score;

	if (m_scoreInventory < 0)
	{
		m_scoreInventory = 0;
	}
}

void Player::addScoreToBank(int amount)
{
	m_scoreBank += amount;
	m_scoreInventory -= amount;
}

void Player::addScoreToKill(int amount)
{
	m_kills += amount;
}

void Player::addScoreToDeath(int amount)
{
	m_deaths += amount;
}

void Player::clear()
{
	m_scoreBank = 0;
	m_scoreInventory = 0;
	m_kills = 0;
	m_deaths = 0;
	m_health = 100;
}

void Player::setReadyStatus(bool status)
{
	m_ready = status;
}

void Player::setLoaded(bool status)
{
	m_loaded = status;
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

DirectX::SimpleMath::Quaternion Player::getRot() const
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

void Player::setRot(DirectX::SimpleMath::Quaternion rot)
{
	m_rot = rot;
}

void Player::setColor(float3 color)
{
	m_color = color;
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

double Player::getPing() const
{
	return m_ping;
}

bool Player::getDig()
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

ServerToClient::ScoreBoardEntry Player::getScoreboardStats() const
{
	ServerToClient::ScoreBoardEntry stats;
	stats.playerName = getClient()->getName();
	stats.bankedScore = getScoreInBank();
	stats.inventoryScore = getScoreInInventory();
	stats.id = getClient()->getId();
	stats.color = getColor();
	stats.kills = m_kills;
	stats.deaths = m_deaths;

	return stats;
}

std::chrono::time_point<std::chrono::steady_clock> Player::getPingSendTime() const
{
	return m_sendTime;
}

std::shared_ptr<std::vector<NetShared::PlayerBomb>> Player::getBombs() const
{
	return m_bombs;
}

void Player::cleanBombs()
{
	for (int i = 0; i < m_bombs->size(); i++)
	{
		if (m_bombs->at(i).exploded)
		{
			m_bombs->erase(m_bombs->begin() + i);
		}
	}
}

void Player::handleBombs(std::vector<NetShared::PlayerBomb> vec)
{
	
	// Check local bombs against stream => Modify/Delete
	for (int i = 0; i < m_bombs->size(); i++)
	{
		bool existsInLatestStream = false;
		for (int j = 0; j < vec.size(); j++)
		{
			if (m_bombs->at(i).bombId == vec.at(j).bombId)
			{
				existsInLatestStream = true;
				m_bombs->at(i).position = vec.at(j).position;
				m_bombs->at(i).rotation = vec.at(j).rotation;
			}
		}

		if (!existsInLatestStream)
			m_bombs->erase(m_bombs->begin() + i);
	}

	// Check stream against local => Create if not found
	for (int i = 0; i < vec.size(); i++)
	{
		bool existsOnServer = false;
		for (int j = 0; j < m_bombs->size(); j++)
			if (vec.at(i).bombId == m_bombs->at(j).bombId)
				existsOnServer = true;

		if (!existsOnServer)
			m_bombs->push_back(vec.at(i));
	}
}
