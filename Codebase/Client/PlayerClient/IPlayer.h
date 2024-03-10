#pragma once
#include "GameObject.h"

class IPlayer {
private:

protected:

public:
	virtual GameObject* getObject() = 0;
	virtual float getMaxHealth() const = 0;
	virtual float getHealth() const = 0;
	virtual int getBagScore() const = 0;
	virtual int getBankScore() const = 0;
	virtual bool isAlive() const = 0;

	virtual void dealDamage(float damage, ClientID sourceID, NetShared::DamageType damageType, float3 damageDirection) = 0;
};