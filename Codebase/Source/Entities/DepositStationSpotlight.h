#pragma once
#include "GameObject.h"
#include "SpotLight.h"
#include "DrawableMesh.h"
#include "DrawableAnimation.h"

class DepositStationSpotlight : public GameObject
{
private:

	enum SpotlightState {
		Inactive = 0,

	};

	const float3 m_spotLightColors[4] = {
		float3(0.f, 0.f, 0.f),  // Off
		float3(1.f, 1.f, 0.8f), // Yellow
		float3(0.f, 0.8f, 0.f), // Green
		float3(0.8f, 0.f, 0.f)  // Red
	};

	DrawableMesh m_spotLightMesh;
	Spotlight m_spotLight;
	float3 m_animationDirEnd;
	float3 m_animationDirStart;
	float m_animationTime;
	float2 m_animationRange;

	void updateSpotlightAnimationDirections();
	void updateSpotlights(double dt);

	void _draw(const float4x4& matrix) override;

public:
	DepositStationSpotlight();
	~DepositStationSpotlight();

	void initSpotLight(float i, float2 animRange);
	void setPosition(float3 position) override;

	void draw(const float4x4& matrix) override;
	void update(double dt) override;

	DirectX::BoundingBox getLocalBoundingBox() const override;
};

