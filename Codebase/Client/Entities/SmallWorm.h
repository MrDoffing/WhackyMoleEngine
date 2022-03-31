#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"
#include "Scene.h"

class SmallWorm : public GameObject {
private:
	static const int m_wormPieces = 5;
	float2 m_wormScaleRange = float2(0.05f, 0.03f);
	float m_growFactor = 2;
	DrawableMesh m_meshPieces[m_wormPieces];
	float m_growTime = RandomFloat(30, 60);
	float m_growTimer = 0;

	float m_speed = RandomFloat(0.25f, 0.4f);

	float m_timer = RandomFloat(0, DirectX::XM_PI);

	float m_headSmoothFactor = 0.0003f;

private:
	void _draw(const float4x4& matrix) override;
	void updateWormParts(double dt);

	void setupWormPieces();

	void onMessage(int type, sf::Packet& message) override;

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void update(double dt) override;

	void initPlacement(float3 position, float3 normal);

	SmallWorm();
};
