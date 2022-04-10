#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"
#include "ThreadedResource.h"
#include "Scene.h"

class SmallWorm : public GameObject {
private:
	float m_growTime = RandomFloat(60, 60);
	float m_growTimer = 0;

	float m_speed = RandomFloat(0.4f, 0.4f);

	float m_timer = RandomFloat(0, DirectX::XM_PI);

	float m_headSmoothFactor = 0.0003f;

	const float m_wormScale = 0.2f;
	static const int m_wormPieceCount = 7;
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

	struct PathfindingPoints : public ThreadedResourceItem {
		std::vector<float3> points;
		void onLoad() override {}
		PathfindingPoints(float3 startPosition, float3 endPosition, MarchingCubeHandler* mc, float timeout) {
			points = mc->pathfind_edge(startPosition, endPosition, timeout);
		}
	};
	ThreadedResource<PathfindingPoints> m_pathfinding;
	int m_activePointIndex = -1;
	bool m_isTraversing = false;
	float m_desiredVelocity;
	const float m_checkpointDistance = 0.2f; // distance needed to move to next pathfinding point

	const float m_distanceUntilDig = 0.15f;
	float m_movedDistance = 0;
	const float m_destructionRadius = 0.315f; // 0.25f

	const float m_acceleration = 0.9f;
	const float m_deacceleration = 0.999f;
	float3 m_velocity;

private:
	void _draw(const float4x4& matrix) override;
	void updateWormParts(double dt);

	void setupWormPieces();

	void accelerateTowardsTarget(float3 target, float3 destination, double dt);

	void onMessage(int type, sf::Packet& message) override;

	float4x4 interpolateRotationMatrices(float4x4 mat1, float4x4 mat2, float factor);

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void update(double dt) override;

	void initPlacement(float3 position, float3 normal);

	SmallWorm();
};
