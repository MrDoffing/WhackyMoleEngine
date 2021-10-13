#pragma once
#include "TypedEvent.h"

// This header file is where all gameplay related events will be stored.

struct DelegatePlayerHealthEvent : TypedEvent<DelegatePlayerHealthEvent>
{
	float percentage = 1.0f;
};

struct DelegatePlayerInventoryEvent : TypedEvent<DelegatePlayerInventoryEvent>
{
	int mineralAmount = 0;
};