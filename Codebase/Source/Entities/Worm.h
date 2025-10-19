#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"
#include "MineralShard.h"
#include "ThreadedResource.h"
#include "PointLight.h"
#include "PathfindingManager.h"
#include "SoundEntity.h"

#define MINERAL_AGGRO_COUNT 20

class Worm : public GameObject {
private:
	enum WormMessage {
		WM_SeekingDestination,
		WM_ReachingShard,
		WM_EatingShard,
		WM_Path,
		WM_ToHost_DamageRay,
		WM_ToHost_DamageSphere,
		WM_DamageRay,
		WM_DamageSphere,
		WM_Death,
		WM_Attacked,
		WM_Eat,
		WM_Ate,
		WM_Grow,
		WM_TerrainDestruction,
		WM_StateChange,
		WM_HuntingPlayer
	};

	const int m_wormPieceStartCount = 7;
	size_t m_wormPieceCount = 0;
	float2 m_wormScaleRange = float2(0.15f, 0.27f);
	float m_wormScale = m_wormScaleRange.x;
	int m_mineralCapacity = 20;//20
	int m_mineralCount = 0;
	const float m_headSmoothFactor = 0.0003f;
	struct BasePiece : public SceneItem {
		friend Worm;
		Worm* parentObject = nullptr;
		const float3 bodyColor = float3(1.f);
		const float3 damagedBodyColor = float3(3, 0, 0);

		const float damageAnimationLength = 1.5f;
		const float damageWiggleAngleIntensity = 3.1415f / 5;
		const int damageWiggleWaves = 15;

		float damageAnimation = 0;
		float scale = 1.f;

		virtual void update(const std::vector<Transformation>& skeleton, size_t i, float dt) = 0;
		virtual void draw() = 0;
		virtual void setScale(float _scale) = 0;
		virtual void setup() = 0;
		virtual bool raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal) = 0;
		virtual Transformation getTransform() = 0;
	};
	struct HeadPiece : public BasePiece {
		enum class BugAnimation {
			Bite,
			Eating,
			Idle
		};
		DrawableAnimation mesh;
		float collisionRadius = 0.15f;
		void update(const std::vector<Transformation>& skeleton, size_t i, float dt) override;
		void draw() override;
		void setScale(float _scale) override;
		void setup() override;
		bool raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal) override;
		Transformation getTransform() override;
		DirectX::BoundingSphere getBoundingSphere() const;
	};
	struct BodyPiece : public BasePiece {
		DrawableMesh mesh;
		struct WormLeg {
			DrawableMesh leg;
			DrawableMesh claw;
			float3 desiredTarget;
			float3 currentTarget;

			float3 legOffset;
			float3 desiredDirection;
		};
		WormLeg legs[2];
		void update(const std::vector<Transformation>& skeleton, size_t i, float dt) override;
		void draw() override;
		void setScale(float _scale) override;
		void setup() override;
		bool raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal) override;
		Transformation getTransform() override;
	};
	struct TailPiece : public BasePiece {
		DrawableMesh mesh;
		void update(const std::vector<Transformation>& skeleton, size_t i, float dt) override;
		void draw() override;
		void setScale(float _scale) override;
		void setup() override;
		bool raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal) override;
		Transformation getTransform() override;
	};
	std::vector<std::shared_ptr<BasePiece>> m_wormPieces;
	std::vector<Transformation> m_armaturePoints; // size = piece count + 1

	const float m_damageAnimationLength = 1.5f;
	const float m_damageWiggleAngleIntensity = 3.1415f / 5;
	const int m_damageWiggleWaves = 15;

	const float m_maxHealth = 150;
	float m_health = m_maxHealth;

	enum WormState {
		Idle,
		HuntingShard,
		HuntingPlayer,
		EatingShard
	} m_state = Idle;
	bool m_playDeathAnimation = false;
	float m_deathAnimationTimer = 0;
	const float m_deathAnimationDuration = 0.75;

	const float m_desiredVelocity_huntPlayer = 1.5f;
	const float m_desiredVelocity_huntShard = 1.0f;
	const float m_desiredVelocity_idle = 0.5f;
	float m_desiredVelocity = m_desiredVelocity_idle;
	const float m_acceleration = 0.9f;
	const float m_deacceleration = 0.999f;
	float3 m_velocity;

	const PathSearchParams m_pathfindingParameters = { // parameters used when searching for path
		PathSearchParams::SearchMode::Edge, // search mode
		1.5f,	// timeout
		40,		// open space weight
		10,		// filled space weight
		1,		// edge space weight
		5		// destination weigth
	}; 
	const float m_checkpointDistance = 0.1f; // distance needed to move to next pathfinding point
	int m_activePointIndex = -1; // current active pathfinding point
	std::vector<float3> m_pathfinding_active;
	PathRequestIdentifier m_pathRequestId = 0;

	const float m_transformHistory_distanceStep = 0.275f;
	float m_transformHistory_distance = 0;
	std::vector<Transformation> m_transformHistory;

	const float m_eatingRange = 0.4f; // minimum eating distance
	const float m_attackingRange = 0.6f; // minimum attacking distance
	const float m_sensingRange = 5.f; // distance bug can sense minerals and players
	const float2 m_destructionRadiusRange = float2(0.24f, 0.43f);
	const float m_attackDamage = 8.f; // damage done each attack cycle
	const float m_attackTime = 0.5f; // time between attacks
	const float m_submissionTime = 3.f; // seconds until bug gives up on hunting player

	const float m_knockbackStrength = 1.0f; // Knockback force (multiplied with normalized direction)

	float m_attackTimer = 0; // attack cooldown timer
	float m_outOfReachTimer = 0; // bug will give up on hunting player if it cant reach him
	bool m_aggro = false;

	std::shared_ptr<MineralShard> m_targetShard;
	PlayerObject* m_targetPlayer = nullptr;
	ClientID m_targetClientId = CLIENT_ID_NULL;

	const float m_eatTime = 1.5f; // time in seconds to eat mineral
	float m_eatingTimer = 0;

	SoundEntity m_sound_bugHiss;
	SoundEntity m_sound_bugHissEnd;
	SoundEntity m_sound_bugInflate;
	SoundEntity m_sound_bugPop;
	SoundEntity m_sound_bugEating;
	SoundEntity m_sound_bugAttack;
	SoundEntity m_sound_bugDig;
	SoundEntity m_sound_bugTakeDamage;
	SoundEntity m_sound_bugWalking;
	SoundEntity m_sound_bugWalkingAngry;

private:
	void _draw(const float4x4& matrix) override;
	void _update(float dt) override;

	void onInitilization() override;
	void onInternalMessage(int type, DataStream& message) override;
	void onExternalMessage(int type, NetworkID networkId_sender, DataStream& message) override;

	// Bug events
	void onDeath();
	void onEat();
	void onAte();
	void onAttack(ClientID clientID, float damage);
	void onTerrainDestruction(float3 position, float radius);
	void onBodyPickHit(size_t bodyIndex);
	void onBodySphereHit(const std::vector<int>& bodyHits);

	bool mayAttack() const;

	void calcPath(float3 startPosition, float3 endPosition);

	void evaluateGoal();

	bool traversePathfinding(float dt);

	static float4x4 interpolateRotationMatrices(float4x4 mat1, float4x4 mat2, float factor);
	static Transformation interpolateTransformations(Transformation transform1, Transformation transform2, float interpolation);
	static float4x4 createRotationMatrix(float3 forward, float3 approxUp);

	void setupWormParts(size_t pieceCount);
	void reevaluateScale(float newScale);
	void updateWormParts(float dt);

	float getGrowFactor() const; // value between 0 and 1
	float getDesiredScale() const; // calc from grow factor
	float getDestructionRadius() const; // calc from grow factor

	void accelerateTowardsTarget(float3 target, float3 destination, float dt);
	void updateDataFlowRotation();

	bool onReachablePosition(float3 position, float3& groundPosition) const;

	void setSpeed(WormState state);

	void clearPath();

	// Worm state change
	void changeState(WormState state);
	void changeState_idle();
	void changeState_shard(std::shared_ptr<MineralShard> shard);
	void changeState_host();
	void changeState_player(PlayerObject* player);

	float calcScore(float3 position, int mineralValue);


public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	bool raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal) const;
	/* Raycasts bug mesh. Damages bug if ray intersects and returns true. */
	bool damageRay(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal, float damage, ClientID clientId);
	/* Damages bug parts based on sphere collision. Returns true if intersected. */
	bool damageSphere(float3 spherePosition, float sphereRadius, float damage, ClientID clientId);
	/* Damages bug parts based on cylinder collision. Returns true if intersected. */
	bool damageCylinder(float3 cylinderStartPos, float3 cylinderEndPos, float cylinderRadius, float damage, ClientID clientId);
	void doDamage(float damage);

	void onDestruction() override;

	void aggroOnPlayer(ClientID clientId);

	Worm();
	~Worm();

};