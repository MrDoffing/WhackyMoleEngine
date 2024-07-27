#pragma once
#include "GameObject.h"

class IPlayer {
private:

protected:

public:
	virtual ClientID getClientId() const = 0;
	virtual float getMaxHealth() const = 0;
	virtual float getHealth() const = 0;
	virtual int getBagScore() const = 0;
	virtual void giveBagScore(int score) = 0;
	virtual int getBankScore() const = 0;
	virtual bool isAlive() const = 0;

	virtual void dealDamage(float damage, ClientID sourceID, NetShared::DamageType damageType, float3 knockback) = 0;
};