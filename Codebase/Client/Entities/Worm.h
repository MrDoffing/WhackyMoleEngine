#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"

class Worm : public GameObject {
private:
	static const int m_wormPieces = 20;
	float2 m_wormScaleRange = float2(0.3f, 0.05f);
	DrawableMesh m_meshPieces[m_wormPieces];
	float3 m_destination;
	bool m_seekDestination = false;

	float m_desiredVelocity = 3.f;
	float m_acceleration = 0.1f;
	float3 m_velocity;

	float m_checkpointDistance = 0.5f;
	int m_activePointIndex = -1;
	std::vector<float3> m_points;

private:
	void _draw(const float4x4& matrix) override;

	void goToPoint(float3 position);

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void update(double dt) override;

	Worm();

};