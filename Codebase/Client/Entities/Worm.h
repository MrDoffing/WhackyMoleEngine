#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"
#include "Scene.h"
#include "ThreadedResource.h"

class Worm : public GameObject {
private:
	enum WormMessage {
		WM_SeekingDestination,
		WM_ReachingShard,
		WM_EatingShard,
		WM_ToHost_DamageRay,
		WM_ToHost_DamageSphere,
		WM_DamageRay,
		WM_DamageSphere,
		WM_Death,
		WM_Attacked
	};

	static const int m_wormPieceCount = 7;
	const float2 m_wormScaleRange = float2(0.2f, 0.15f);
	const float m_wormScale = 1.f;
	const float3 m_bodyColor = float3(1.f);
	const float3 m_damagedBodyColor = float3(1, 0, 0);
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
		};
		WormLeg legs[2];
	};
	WormPiece m_wormPieces[m_wormPieceCount];
	Transformation m_armaturePoints[m_wormPieceCount + 1];

	const float m_damageAnimationLength = 2.f;

	const float m_maxHealth = 250;
	float m_health = m_maxHealth;

	enum WormState {
		Inactive,
		WaitingForPath,
		SeekingDestination,
		ReachingShard,
		EatingShard,
		Attacking
	} m_state = Inactive;

	const float m_desiredVelocity_huntPlayer = 3.0f;
	const float m_desiredVelocity_huntShard = 1.5f;
	const float m_desiredVelocity_idle = 0.5f;
	float m_desiredVelocity = 1.5f;
	const float m_acceleration = 0.9f;
	const float m_deacceleration = 0.999f;
	float3 m_velocity;

	const float m_distanceUntilDig = 0.15f;
	float m_movedDistance = 0;

	const float m_pathfinding_timeout = 2.f; // pathfinding search will stop after 2 seconds and return blank
	const float m_checkpointDistance = 0.5f; // distance needed to move to next pathfinding point
	int m_activePointIndex = -1; // current active pathfinding point
	struct PathfindingPoints : public ThreadedResourceItem {
		std::vector<float3> points;
		void onLoad() override {}
		PathfindingPoints(float3 startPosition, float3 endPosition, MarchingCubeHandler* mc, float timeout) {
			points = mc->pathfind(startPosition, endPosition, timeout);
		}
	};
	ThreadedResource<PathfindingPoints> m_pathfinding;
	std::vector<float3> m_pathfinding_client;

	const float m_walkingRange = 1.0f; // minimum walking distance
	const float m_eatingRange = 0.2f; // minimum eating distance
	const float m_attackingRange = 0.6f; // minimum attacking distance
	const float m_shardSmellRange = 5.f;
	const float m_destructionRadius = 0.315f; // 0.25f

	std::shared_ptr<MineralShard> m_targetShard;
	float3 m_targetShard_client;

	const float m_eatTime = 2.f; // time in seconds to eat mineral
	float m_eatingTimer = 0;
	size_t m_shardsEaten = 0;

	const float m_attackTime = 0.5f;
	float m_attackTimer = 0;

	bool m_localMarkForDeletion = false;

private:
	void _draw(const float4x4& matrix) override;

	void onDeath();

	void updateWormParts(double dt);

	void stateChange_Inactive();
	void stateChange_WaitingForPath(float3 position);
	void stateChange_SeekingDestination();
	void stateChange_ReachingShard(const std::shared_ptr<MineralShard>& shard);
	void stateChange_EatingShard(const std::shared_ptr<MineralShard>& shard);

	void goToPoint(float3 position);
	void accelerateTowardsTarget(float3 target, float3 destination, double dt);

	void onMessage(int type, sf::Packet& message) override;

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void update(double dt) override;

	bool damageRay(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal, float damage);
	void damageSphere(float3 spherePosition, float sphereRadius, float damage);
	void doDamage(float damage);

	void markForDeletion() override;

	Worm();

};