#pragma once
#include "ClientID.h"

class TagInterface_Health {
private:
	float m_maxHealth = 100;
	float m_health = m_maxHealth;
private:
	virtual void onDeath() = 0;
public:
	float getHealth() const { return m_health; }
	float getMaxHealth() const { return m_maxHealth; }
	bool isDead() const { return m_health <= 0; }
	void dealDamage(float damage) {
		if (damage <= 0)
			return;
		m_health -= damage;
		if (m_health <= 0) {
			m_health = 0; // clamp to zero
			onDeath();
		}
	}
};

class TagInterface_Reflectable {
public:
	virtual void onReflect(float3 sourcePosition, ClientID ownerId) = 0;
};