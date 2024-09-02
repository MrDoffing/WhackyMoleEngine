#pragma once
#include "PlayerStateMessages.h"

class I_PlayerEvents
{
public:
	virtual void onHealthChanged(float previousHealth) = 0;
	virtual void onBagChanged(int previousBag) = 0;
	virtual void onBankChanged(int previousBank) = 0;

	virtual void onPlayerStateMessage(PlayerStateMessage messageType, DataStream& message) = 0;
};