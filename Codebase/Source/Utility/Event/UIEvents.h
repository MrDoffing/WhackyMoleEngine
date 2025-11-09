#pragma once
#include "TypedEvent.h"
#include "NetworkUtility.h"
#include "Color.h"
#include <string>

// This header file is where all UI related events will be stored.
// Examples include: UI button clicks and forwarding of information to the UI.
// As we will have quite few UI states, it improves readability keeping them away from other events.
// input events are NOT part of UI events, they are instead grouped up in "InputEvents.h",
// As they can apply to quite few things outside of UI, even if the UI will use them.

// Setting events
struct DelegateUIScaleEvent : TypedEvent<DelegateUIScaleEvent>
{
	float percentage = 1.0f;
};

struct LocalizationChangedEvent : TypedEvent<LocalizationChangedEvent>
{
	std::string languageCode;
};

// Player events
struct PlayerNearDepositStationEvent : TypedEvent<PlayerNearDepositStationEvent>
{
	bool nearby = false;
	bool depositing = false;
	bool contested = false;
	int depositNumber = 0;
	float3 depositStationPosition;
	float speed = 0;
	int stationInventory = 0;
	int stationCapacity = 1;
};

struct GrapplingCooldownEvent : TypedEvent<GrapplingCooldownEvent>
{
	float percentage = 1.0f;
};

struct GrapplingChargeEvent : TypedEvent<GrapplingChargeEvent>
{
	int chargesRemaining = 0;
};

struct GrapplingReachabilityEvent : TypedEvent<GrapplingReachabilityEvent>
{
	bool reachability = false;
};

struct JetpackChargeEvent : TypedEvent<JetpackChargeEvent>
{
	float percentage = 1.0f;
};

struct BombCooldownEvent : TypedEvent<BombCooldownEvent>
{
	float percentage = 1.0f;
};

struct BombFuseAndExplosionEvent : TypedEvent<BombFuseAndExplosionEvent>
{
	float detonationCountDown = 0.0f;
};

struct WeaponSwitchEvent : TypedEvent<WeaponSwitchEvent>
{
	enum class ActiveTool {
		MeleeTool,
		ExplosiveTool
	} activeTool;
};

struct DetonableInfoEvent : TypedEvent<DetonableInfoEvent>
{
	int nrOfDetonablesLeft = 5;
};

struct PlayerDeadEvent : TypedEvent<PlayerDeadEvent>
{
	bool dead = false;
	float timer = 0.0f;
	int inventoryScore = 0;
};

struct GameTimeEvent : TypedEvent<GameTimeEvent>
{
	float timeLeft = 0.0f;
};

// Triggered when player/team wins game
struct GameOverEvent : TypedEvent<GameOverEvent>
{
};

// Triggered after player/teams has won and post game match delay is over
struct GameCompletedEvent : TypedEvent<GameCompletedEvent>
{
};

struct FPSEvent : TypedEvent<FPSEvent>
{
	int fps = 0;
};

struct NetworkProtocolEvent : TypedEvent<NetworkProtocolEvent>
{
	std::string protocol = "offline";
};

struct DropAmountEvent : TypedEvent<DropAmountEvent>
{
	int minerals = 0;
};

struct RenderDamageFlashEvent : TypedEvent<RenderDamageFlashEvent>
{
	float healthChanged = 0.f;
};

struct HealingEvent : TypedEvent<HealingEvent>
{
	float healthPercentage = 1.0f;
};

struct RenderHitMarkerEvent : TypedEvent<RenderHitMarkerEvent>
{
	NetShared::DamageType weapontype = NetShared::DamageType::Pickaxe;
};

struct UpdateKillfeedEvent : TypedEvent<UpdateKillfeedEvent>
{
	enum class WhoIsPlayer { None = 0, Victim = 1, Murderer = 2, Both = 3 }; // maybe move
	ClientID victimId{};
	ClientID killerId{};
	NetShared::DamageType weapon{};
};

struct HotspotSpawnedEvent : TypedEvent<HotspotSpawnedEvent>
{
};

struct DepositActiveEvent : TypedEvent<DepositActiveEvent>
{
	int stationId = -1;
	bool active = false;
	double inactiveDuration = 1.0;
};

struct DepositOpenEvent : TypedEvent<DepositOpenEvent>
{
	int stationId = -1;
	bool isOpen = false;
};

struct MossQualityChangedEvent : TypedEvent<MossQualityChangedEvent>
{
	enum class MossQualitySetting
	{
		high,
		medium,
		low,
		basic,
		none
	};
	MossQualitySetting mossQuality = MossQualitySetting::high;
};

struct SupplyLoadoutQuickViewEvent : TypedEvent<SupplyLoadoutQuickViewEvent>
{
	enum ToolControls {
		MeleeTool,
		ExplosiveTool,
		MovementTool
	};
	ToolControls toolType = ToolControls::MeleeTool;
	std::wstring toolName;
	struct ControlSetupInfo {
		std::wstring svgIcon;
		std::wstring actionName;
		int controls_controlFunction; // enum Controls::ControlFunction
		std::wstring description;
	};
	std::vector<ControlSetupInfo> controlsInfo;
};

struct NotificationEvent : TypedEvent<NotificationEvent>
{
	enum NotificationType
	{
		Info,
		Warning,
		Error
	};
	NotificationType type = NotificationType::Info;
	std::wstring title;
	std::wstring message;
};