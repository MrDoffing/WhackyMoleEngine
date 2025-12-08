#pragma once
#include "GameObject.h"
#include "SoundEntity.h"
#include "EventListener.h"
#include "DepositStationSpotlight.h"

class PlayerState;

class DepositStation : public GameObject , public EventListener
{
private:
	bool m_isInitialized = false;
	bool m_withinDistance;
	DrawableMesh m_mesh;
	float3 m_color;

	int m_stationId = -1; // Unique ID for each bank in a match. Used for network stuff.

	int m_stationInventory = 0;
	int m_stationCapacity = 20;
	const float m_stationRadius = 1.0f;
	const float m_depositVerticalTolerance = 0.25f;

	const float m_minDepositRate = 0.4f; // Inital interval between deposits in seconds
	const float m_maxDepositRate = 0.12f; // Interval between deposits in seconds
	float m_depositRate = m_minDepositRate; //Interval between deposits. Decreases when large number of minerals are deposited
	float m_depositTimer = 0.0f;
	int m_originalInventory = 0; //Inventory when the player started to deposit
	int m_depositNumber = 0; //Number of minerals deposited in current deposit session
	bool m_depositing = false;

	bool m_active = false;
	bool m_isOpen = false;
	bool m_activeEventSent = false;
	double m_inactiveDuration = 30.0;
	double m_inactiveTimer = 0.0;
	
	bool m_tutorialCart = false;

	bool m_contested = false;
	
	const int m_shardsToDrop = 8; 
	int m_nrOfDroppedShards = m_shardsToDrop; // Controls if station should spawn shards on ascension
	float m_shardDropTimer = 0.4f;

	Sound m_depositDeniedSound;
	SoundEntity m_depositAvailableSound;
	SoundEntity m_depositCloseSound;
	std::vector<std::string> m_depositPointSounds =
	{
		"depositing_mineral_1",
		"depositing_mineral_2",
		"depositing_mineral_3",
		"depositing_mineral_4"
	};

	DepositStationSpotlight m_spotLights[2];

	float m_mapHeight = 0;	// Height of map. (mc.scale.y) Used for creating chain into ceiling

	DrawableAnimation m_pileAnimation;
	float m_depositedAmountTotalAnimated = 0.f;	// The amount of minerals that has been animated. Trails after m_storedMinerals for softer animation

	float3 m_targetPosition; // set by scenemanager when bacoming active. Target for lowering animation.
	float3 m_activeAnimationStartOffset = float3(0, 30, 0);
	float3 m_activeAnimationStartPosition;
	float m_activeAnimationTimer = 0.f;
	float m_activeAnimationDuration = 6.f; // 
	enum AnimationStateEnum {
		Descending = 0,
		Idle = 1,
		Ascending = 2,
		Inactive = 3
	} m_animationState = Idle;

	// platform
	float m_foamWidth = 1.6f;
	float m_foamHeight = 0.22f;
	float m_foamOffset = -0.15f - m_foamHeight;
	UINT8 m_foamStrength = 5u; //180u;
	float m_foamUpdateTimer = 0.f;
	float m_foamUpdateTickrate = 0.25f/4;
	bool m_foamActive = false;

	size_t m_protectedAreaId = 0;

	void initSpotLights();
	void updateSpotlights(float dt);
	void updatePileAnimation(float dt);
	void sendInteractUIEvent();
	void startActiveAnimation();
	void startInactiveAnimation();
	void updateAnimation(float dt);
	void updateFoam(float dt);
	void dropMineralShards();
	void _draw(const float4x4& matrix) override;
	void _update(float dt) override;
	void onEvent(const Event* e);
	void spawnPlatform();
	bool isPositionEligibleForDeposit(const float3& position) const;
	bool isPlayerWithinDepositVolume(const PlayerState& player) const;

	BIND_MULTICAST1(onInventoryChange, int);
	
	BIND_MULTICAST(closeStation);

	BIND_MULTICAST1(onMoveStation, float3);
	void moveStation();

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void updateSpotLightsPosition();
	
	bool getActive() const;
	bool isOpen() const;
	int getStationId() const;

	//Return number of players and bots within deposit radius. Used by BotPlayer as well.
	int getNrOfPlayersInStationRange();
	bool isContestedByOpponents() const;
	// Return true if one player is within deposit radius and have minerals in bag.
	bool isPlayerDepositing();
	
	std::wstring getInventoryPercentage();
	void setTargetPosition(float3 target);

	bool raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal);

	BIND_MULTICAST2(init, float, int); // init: mapHeight, stationId

	BIND_OWNER2(depositScore, int, ClientID);

	DepositStation();
	~DepositStation();
};

