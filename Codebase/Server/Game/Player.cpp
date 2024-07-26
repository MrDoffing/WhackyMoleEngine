#include "pch.h"
#include "Player.h"

std::shared_ptr<GameClientConnection> Player::getClient() const
{
	return m_client;
}

Player::Player(std::shared_ptr<GameClientConnection> client) : m_client(client)
{
	m_ready = false;
}

Player::~Player()
{

}

void Player::setBot(bool isBot)
{
	m_isBot = isBot;
}

bool Player::isBot() const
{
	return m_isBot;
}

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
	int depositAmount = min(m_scoreInventory, amount); // ensure it doesnt deposit more than is available
	m_scoreBank += depositAmount;
	m_scoreInventory -= depositAmount;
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
	m_dead = false;
}

void Player::setReadyStatus(bool status)
{
	m_ready = status;
	m_resyncReadyData = true;
}

void Player::setLoaded(bool status)
{
	m_loaded = status;
}

bool Player::getReadyStatus() const
{
	return m_ready || m_isBot; // bot is always ready
}

bool Player::getLoaded() const
{
	return m_loaded || m_isBot; // bot has always loaded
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
	m_resyncReadyData = true;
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

bool Player::queryResyncReadySetData()
{
	bool resync = false;

	// check resync var
	if (m_resyncReadyData) {
		resync = true;
		m_resyncReadyData = false;
	}

	// check if name changed
	std::string currName = (getClient() == nullptr ? "" : getClient()->getName());
	if(m_previousName != getClient()->getName()) {
		resync = true;
		m_previousName = currName;
	}

	return resync;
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
	stats.id = getClient()->getClientId();
	stats.color = getColor();
	stats.kills = m_kills;
	stats.deaths = m_deaths;

	return stats;
}

std::chrono::time_point<std::chrono::steady_clock> Player::getPingSendTime() const
{
	return m_sendTime;
}
