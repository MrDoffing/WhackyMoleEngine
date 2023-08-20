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

struct StartEditorEvent : TypedEvent<StartEditorEvent> {};

struct SpawnPowerUp : TypedEvent<SpawnPowerUp>
{
	float3 position = float3(0.f);
	SpawnPowerUp(float3 i) : position(i) { dispatch(); };
};

struct Event_PowerupPickup_QuickPick : TypedEvent<Event_PowerupPickup_QuickPick>
{	
};
struct Event_PowerupPickup_Cluster : TypedEvent<Event_PowerupPickup_Cluster>
{	
};
struct Event_PowerupPickup_QuickGrapple : TypedEvent<Event_PowerupPickup_QuickGrapple>
{	
};
struct Event_PowerupPickup_EnemyOnScanner : TypedEvent<Event_PowerupPickup_EnemyOnScanner>
{
};

struct Event_PowerupPickup : TypedEvent<Event_PowerupPickup>
{
	int type = -1; //PowerupType 
	float duration = 0;
};

struct BenchmarkEvent : TypedEvent<BenchmarkEvent>
{
};

struct BenchmarkFinishedEvent : TypedEvent<BenchmarkFinishedEvent>
{
	std::vector<float> gameLoop;
	std::vector<float> update;
	std::vector<float> draw;
};

struct PlayerDamagedEvent : TypedEvent<PlayerDamagedEvent>
{
	float damage = 0;
	int sourceId = -1;
	int targetId = -1;
	int damageType = -1; // NetShared::DamageType
};
