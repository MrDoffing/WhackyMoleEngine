#pragma once
#include "PlayerStateMessages.h"

class I_PlayerEvents
{
public:
	virtual void onHealthChanged(float previousHealth) = 0;
	virtual void onBagChanged(int previousBag) = 0;
	virtual void onBankChanged(int previousBank) = 0;
	virtual void onDeath() = 0;
	virtual void onRespawn(float3 position) = 0;
	virtual void onRegenerate(bool isStarting) = 0;
	virtual void onKnockback(float3 knockback) = 0;
	// Only used by EnemyPlayer
	virtual void onPlayerStateMessage(PlayerStateMessage messageType, DataStream& message) = 0;
};