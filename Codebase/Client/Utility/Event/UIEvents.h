#pragma once
#include "TypedEvent.h"

// This header file is where all UI related events will be stored.
// Examples include: UI button clicks and forwarding of information to the UI.
// As we will have quite few UI states, it improves readability keeping them away from other events.
// input events are NOT part of UI events, they are instead grouped up in "InputEvents.h",
// As they can apply to quite few things outside of UI, even if the UI will use them.

struct DelegateUIScaleEvent : TypedEvent<DelegateUIScaleEvent>
{
	float percentage = 1.0f;
};

struct PlayerNearDepositStationEvent : TypedEvent<PlayerNearDepositStationEvent>
{
	bool nearby = false;
};

struct PlayerDeadEvent : TypedEvent<PlayerDeadEvent>
{
	bool dead = false;
	float timer = 0;
};