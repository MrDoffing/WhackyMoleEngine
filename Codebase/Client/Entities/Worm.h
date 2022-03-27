#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"
#include "Scene.h"
#include "ThreadedResource.h"

class Worm : public GameObject {
private:
	static const int m_wormPieceCount = 20;
	float2 m_wormScaleRange = float2(0.3f, 0.05f);
	float3 m_bodyColor = float3(184 / 255.f, 66 / 255.f, 66 / 255.f);
	float3 m_damagedBodyColor = float3(1, 0, 0);
	struct WormPiece {
		DrawableMesh mesh;
		float damageAnimation = 0;
	};
	WormPiece m_wormPieces[m_wormPieceCount];

	const float m_damageAnimationLength = 2.f;

	const float m_maxHealth = 100;
	float m_health = m_maxHealth;

	enum WormState {
		Inactive,
		WaitingForPath,
		SeekingDestination,
		ReachingShard,
		EatingShard
	} m_state = Inactive;

	const float m_desiredVelocity_huntShard = 1.5f;
	const float m_desiredVelocity_idle = 0.5f;
	float m_desiredVelocity = 1.5f;
	const float m_acceleration = 0.9f;
	const float m_deacceleration = 0.999f;
	float3 m_velocity;

	const float m_distanceUntilDig = 0.2f;
	float m_movedDistance = 0;

	const float m_checkpointDistance = 0.5f; // distance needed to move to next pathfinding point
	int m_activePointIndex = -1; // current active pathfinding point
	struct PathfindingPoints : public ThreadedResourceItem {
		std::vector<float3> points;
		void onLoad() override {}
		PathfindingPoints(float3 startPosition, float3 endPosition, MarchingCubeHandler* mc) {
			points = mc->pathfind(startPosition, endPosition);
		}
	};
	ThreadedResource<PathfindingPoints> m_pathfinding;

	const float m_walkingRange = 1.5f; // minimum walking distance
	const float m_eatingRange = 0.3f; // minimum eating distance
	const float m_shardSmellRange = 4.f;
	const float m_destructionRadius = 0.4f;

	std::shared_ptr<MineralShard> m_targetShard;

	const float m_eatTime = 3; // time in seconds to eat mineral
	float m_eatingTimer = 0;
	size_t m_shardsEaten = 0;

private:
	void _draw(const float4x4& matrix) override;

	void onDeath();

	void updateWormParts(double dt);

	void goToPoint(float3 position);
	void accelerateTowardsTarget(float3 target, float3 destination, double dt);

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void update(double dt) override;

	bool damageRay(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal, float damage);
	void damageSphere(float3 spherePosition, float sphereRadius, float damage);
	void doDamage(float damage);

	Worm();

};