#pragma once
#include "NetworkUtility.h"

class PlayerObject;

class I_Player {
private:

protected:

public:
	virtual PlayerObject* getPlayerObject() const = 0;
	virtual const PlayerData& getPlayerData() const = 0;
	virtual ClientID getClientId() const = 0;
	virtual float getMaxHealth() const = 0;
	virtual float getHealth() const = 0;
	virtual int getBagScore() const = 0;
	virtual void giveBagScore(int score) = 0;
	virtual int getBankScore() const = 0;
	virtual void giveBankScore(int score) = 0;
	virtual bool isAlive() const = 0;
	virtual void earnKill() = 0;
	virtual void dealDamage(float damage, ClientID sourceID, NetShared::DamageType damageType, float3 knockback) = 0;
};

class I_PlayerForwarder : public I_Player {
private:
	I_Player* m_player = nullptr;

	PlayerData m_dummy;

protected:
	void setPlayerInterface(I_Player* player) {
		m_player = player;
	}
	I_Player* getPlayerInterface() const {
		return m_player;
	}

public:

	PlayerObject* getPlayerObject() const override { return (m_player ? m_player->getPlayerObject() : nullptr); }
	const PlayerData& getPlayerData() const override { return m_player ? m_player->getPlayerData() : m_dummy; }
	ClientID getClientId() const override { return (m_player ? m_player->getClientId() : CLIENT_ID_NULL); }
	float getMaxHealth() const override { return (m_player ? m_player->getMaxHealth() : 0); }
	float getHealth() const override { return (m_player ? m_player->getHealth() : 0); }
	int getBagScore() const override { return (m_player ? m_player->getBagScore() : 0); }
	void giveBagScore(int score) override { if(m_player) m_player->giveBagScore(score); }
	int getBankScore() const override { return (m_player ? m_player->getBankScore() : 0); }
	void giveBankScore(int score) override { if (m_player) m_player->giveBankScore(score); }
	bool isAlive() const override { return (m_player ? m_player->isAlive() : false); }
	void earnKill() override { if (m_player) m_player->earnKill(); }
	void dealDamage(float damage, ClientID sourceID, NetShared::DamageType damageType, float3 knockback) override {
		if (m_player) 
			m_player->dealDamage(damage, sourceID, damageType, knockback);
	}
};