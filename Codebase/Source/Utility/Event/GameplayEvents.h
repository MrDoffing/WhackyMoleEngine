#pragma once
#include "TypedEvent.h"
#include "ClientID.h" // I generally dont want to include stuff here but this is more helpful than hurtful.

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

struct PlayerDisconnectedEvent : TypedEvent<PlayerDisconnectedEvent>
{
	ClientID clientId = CLIENT_ID_NULL;
};

struct StartEditorEvent : TypedEvent<StartEditorEvent> {};

struct Event_PickedUpPowerup : TypedEvent<Event_PickedUpPowerup>
{
	int type = -1; //PowerupType 
	ClientID clientId = CLIENT_ID_NULL; // player claimer
};

struct Event_PowerupActivated : TypedEvent<Event_PowerupActivated>
{
	int type = -1; //PowerupType 
	ClientID clientId = CLIENT_ID_NULL; // player activating it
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
	ClientID sourceId = CLIENT_ID_NULL;
	ClientID targetId = CLIENT_ID_NULL;
	int damageType = -1; // NetShared::DamageType
};

struct Event_ClaimedPowerupShard : TypedEvent<Event_ClaimedPowerupShard>
{
	ClientID clientId_claimer = CLIENT_ID_NULL;
	int nrOfMinerals = 0;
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
	ClientID botID = CLIENT_ID_NULL;
	float3 knockback;
};

struct HitMineralEvent : TypedEvent<HitMineralEvent>
{
	
};

struct TutorialStationEvent : TypedEvent<TutorialStationEvent>
{

};

struct TutorialBotEvent : TypedEvent<TutorialBotEvent>
{

};

struct LobbyCountdownStartedEvent : TypedEvent<LobbyCountdownStartedEvent>
{

};

struct ForceLeaveScoreboardStateEvent : TypedEvent<ForceLeaveScoreboardStateEvent>
{

};

struct UpgradeEvent : TypedEvent<UpgradeEvent>
{
	enum Upgrade {
		PickaxeTier1,
		PickaxeTier2,
		PickaxeTier3,
		PickaxeRadius1,
		PickaxeRadius2,
		PickaxeRadius3,
		PickaxeSpeed1,
		PickaxeSpeed2,
		PickaxeSpeed3,
		BuyBomb,
		BombStrength1,
		BombStrength2,
		BombStrength3,
		BombCooldown1,
		BombCooldown2,
		BombCooldown3,
		BuyGrapple,
		LENGTH
	} upgrade;
};