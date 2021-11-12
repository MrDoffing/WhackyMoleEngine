#pragma once
#include "TypedEvent.h"

// This header file is where all gameplay related events will be stored.

struct DelegatePlayerHealthEvent : TypedEvent<DelegatePlayerHealthEvent>
{
	float currentHealth = 0.0f;
	float maxHealth = 0.0f;
};

struct DelegatePlayerInventoryEvent : TypedEvent<DelegatePlayerInventoryEvent>
{
	int mineralInventory = 0;
	int mineralBank = 0;
};

struct StartGameEvent : TypedEvent<StartGameEvent>
{

};