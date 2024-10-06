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

struct StartMatchEvent : TypedEvent<StartMatchEvent>
{

};

struct StartEditorEvent : TypedEvent<StartEditorEvent> {};

struct SpawnPowerUp : TypedEvent<SpawnPowerUp>
{
	float3 position = float3(0.f);
	SpawnPowerUp(float3 i) : position(i) { dispatch(); };
};

struct Event_PickedUpPowerup : TypedEvent<Event_PickedUpPowerup>
{
	int type = -1; //PowerupType 
	uint64_t clientId = UINT64_MAX; // player claimer
};

struct Event_PowerupEffect : TypedEvent<Event_PowerupEffect>
{
	int type = -1; //PowerupType 
	uint64_t clientId = UINT64_MAX; // effect claimer
	float duration = 0;
	bool isActivated = true; // true = powerup activated, false = powerup duration ended.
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
	uint64_t sourceId = UINT64_MAX; // ClientId
	uint64_t targetId = UINT64_MAX; // ClientId
	int damageType = -1; // NetShared::DamageType
};

struct Event_ClaimedPowerupShard : TypedEvent<Event_ClaimedPowerupShard>
{
	uint64_t clientId_claimer = UINT64_MAX; // ClientId
	int nrOfMinerals = 0;
};

struct Event_TerrainDestruction : TypedEvent<Event_TerrainDestruction>
{
	float3 position;
	float radius = 0;
	float smoothingDataRange = 0.5f;
	UINT8 destructionCause = 0; // enum NetShared::TerrainDestructionCause;
};

struct CloseDepositStation : TypedEvent<CloseDepositStation>
{
	int stationId = -1;
};

struct MoveDepositStation : TypedEvent<MoveDepositStation>
{
	int stationId = -1;
};

struct DepositInfoEvent : TypedEvent<DepositInfoEvent>
{
	int stationId = -1;
	int stationInventory = -1;
	int stationCapacity = -1;
};

struct KnockBackEvent : TypedEvent<KnockBackEvent>
{
	float3 knockback;
};

struct BotKnockBackEvent : TypedEvent<BotKnockBackEvent>
{
	uint64_t botID = UINT64_MAX;
	float3 knockback;
};