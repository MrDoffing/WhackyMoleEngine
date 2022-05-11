#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"
#include "Scene.h"
#include "ThreadedResource.h"
#include "PointLight.h"
#include "PathfindingManager.h"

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
		WM_StateChange,
	};

	const int m_wormPieceStartCount = 6;
	size_t m_wormPieceCount = 0;
	float2 m_wormScaleRange = float2(0.15f, 0.27f);
	float m_wormScale = m_wormScaleRange.x;
	int m_mineralCapacity = 20;//20
	int m_mineralCount = 0;
	const float m_headSmoothFactor = 0.0003f;
	const float3 m_bodyColor = float3(1.f);
	const float3 m_damagedBodyColor = float3(3, 0, 0);
	struct WormPiece {
		DrawableMesh mesh;
		float damageAnimation = 0;
		struct WormLeg {
			DrawableMesh leg;
			DrawableMesh claw;
			float3 desiredTarget;
			float3 currentTarget;

			float3 legOffset;
			float3 desiredDirection;

			Sound walkSound;
		};
		WormLeg legs[2];
	};
	std::vector<WormPiece> m_wormPieces;
	std::vector<Transformation> m_armaturePoints; // size = piece count + 1

	const float m_damageAnimationLength = 1.5f;
	const float m_damageWiggleAngleIntensity = 3.1415f / 5;
	const int m_damageWiggleWaves = 15;

	const float m_maxHealth = 200;
	float m_health = m_maxHealth;

	enum WormState {
		Idle,
		HuntingShard,
		HuntingPlayer,
		HuntingHost
	} m_state = Idle;

	const float m_desiredVelocity_huntPlayer = 1.5f;
	const float m_desiredVelocity_huntShard = 1.0f;
	const float m_desiredVelocity_idle = 0.5f;
	float m_desiredVelocity = m_desiredVelocity_idle;
	const float m_acceleration = 0.9f;
	const float m_deacceleration = 0.999f;
	float3 m_velocity;

	const float m_pathfinding_timeout = 1.5f; // pathfinding search will stop after 2 seconds and return blank
	const float m_checkpointDistance = 0.1f; // distance needed to move to next pathfinding point
	int m_activePointIndex = -1; // current active pathfinding point
	std::vector<float3> m_pathfinding_active;
	PathRequestIdentifier m_pathRequestId = 0;

	const float m_transformHistory_distanceStep = 0.275f;
	float m_transformHistory_distance = 0;
	std::vector<Transformation> m_transformHistory;

	const float m_eatingRange = 0.4f; // minimum eating distance
	const float m_attackingRange = 0.5f; // minimum attacking distance
	const float m_sensingRange = 5.f; // distance bug can sense minerals and players
	const float2 m_destructionRadiusRange = float2(0.24f, 0.43f);
	const float m_attackDamage = 15.f; // damage done each attack cycle
	const float m_attackTime = 0.5f; // time between attacks
	const float m_submissionTime = 3.f; // seconds until bug gives up on hunting player
	const int m_mineralAggroCount = 15;

	float m_attackTimer = 0; // attack cooldown timer
	float m_outOfReachTimer = 0; // bug will give up on hunting player if it cant reach him
	bool m_aggro = false;

	std::shared_ptr<MineralShard> m_targetShard;
	float3 m_targetShard_client;
	std::shared_ptr<EnemyPlayer> m_targetPlayer;

	const float m_eatTime = 1.5f; // time in seconds to eat mineral
	float m_eatingTimer = 0;

private:
	void _draw(const float4x4& matrix) override;

	void onDeath();
	void onEat();
	void onAttack();

	bool mayAttack() const;

	void calcPath(float3 startPosition, float3 endPosition);

	void evaluateGoal();

	bool traversePathfinding(double dt);

	static float4x4 interpolateRotationMatrices(float4x4 mat1, float4x4 mat2, float factor);
	static Transformation interpolateTransformations(Transformation transform1, Transformation transform2, float interpolation);
	static float4x4 createRotationMatrix(float3 forward, float3 approxUp);

	void setupWormParts(size_t pieceCount);
	void reevaluateScale(float newScale);
	void updateWormParts(double dt);

	float getGrowFactor() const; // value between 0 and 1
	float getDesiredScale() const; // calc from grow factor
	float getDestructionRadius() const; // calc from grow factor

	void accelerateTowardsTarget(float3 target, float3 destination, double dt);
	void updateDataFlowRotation();

	bool onReachablePosition(float3 position, float3& groundPosition) const;

	void setSpeed(WormState state);

	void clearPath();

	void changeState(WormState state);
	void changeState_idle();
	void changeState_shard(std::shared_ptr<MineralShard> shard);
	void changeState_host();
	void changeState_player(std::shared_ptr<EnemyPlayer> player);

	float calcScore(float3 position, int mineralValue);

	void onMessage(int type, sf::Packet& message) override;

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void update(double dt) override;

	/* Raycasts bug mesh. Damages bug if ray intersects and returns true. */
	bool damageRay(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal, float damage, int serverID);
	/* Damages bug parts based on sphere collision. Returns true if intersected. */
	bool damageSphere(float3 spherePosition, float sphereRadius, float damage, int serverID);
	void doDamage(float damage);

	void onDestruction() override;

	void aggroOnPlayer(int serverID);

	Worm();

};