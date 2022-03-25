#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"
#include "Scene.h"
#include "ThreadedResource.h"

class Worm : public GameObject {
private:
	static const int m_wormPieces = 20;
	float2 m_wormScaleRange = float2(0.3f, 0.05f);
	DrawableMesh m_meshPieces[m_wormPieces];

	enum WormState {
		Inactive,
		WaitingForPath,
		SeekingDestination,
		ReachingShard,
		EatingShard
	} m_state = Inactive;

	float m_desiredVelocity_huntShard = 1.5f;
	float m_desiredVelocity_idle = 0.5f;
	float m_desiredVelocity = 1.5f;
	float m_acceleration = 0.9f;
	float m_deacceleration = 0.999f;
	float3 m_velocity;

	float m_distanceUntilDig = 0.2f;
	float m_movedDistance = 0;

	float m_checkpointDistance = 0.5f; // distance needed to move to next pathfinding point
	int m_activePointIndex = -1; // current active pathfinding point
	struct PathfindingPoints : public ThreadedResourceItem {
		std::vector<float3> points;
		void onLoad() override {}
		PathfindingPoints(float3 startPosition, float3 endPosition, MarchingCubeHandler* mc) {
			points = mc->pathfind(startPosition, endPosition);
		}
	};
	ThreadedResource<PathfindingPoints> m_pathfinding;

	float m_walkingRange = 1.5f; // minimum walking distance
	float m_eatingRange = 0.3f; // minimum eating distance
	float m_shardSmellRange = 4.f;
	float m_destructionRadius = 0.4f;

	std::shared_ptr<MineralShard> m_targetShard;

	float m_eatTime = 3; // time in seconds to eat mineral
	float m_eatingTimer = 0;

private:
	void _draw(const float4x4& matrix) override;

	void updateWormParts();

	void goToPoint(float3 position);
	void accelerateTowardsTarget(float3 target, float3 destination, double dt);

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void update(double dt) override;

	Worm();

};