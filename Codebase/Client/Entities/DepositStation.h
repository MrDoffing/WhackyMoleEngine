#pragma once
#include "GameObject.h"
#include "SpotLight.h"
#include "DrawableMesh.h"

class DepositStation : public GameObject
{
private:
	bool m_withinDistance;
	std::string m_model;
	float3 m_color;

	int m_storedMinerals;
	float m_stationRadius;

	DrawableMesh m_spotLightMesh[2];
	Spotlight m_spotLight[2]; 
	float3 m_animationDirEnd[2];
	float3 m_animationDirStart[2];
	float m_animationTime;

	void initSpotLights();
	void updateSpotlightAnimationDirections();
	void updateSpotlights(double dt);
	void sendIneractUIEvent();
	void _draw(const float4x4& matrix) override;
public:
	DepositStation(float3 position = float3(0.0f, 0.0f, 0.0f));
	virtual ~DepositStation() = default;

	DirectX::BoundingBox getLocalBoundingBox() const override;
	void update(double dt) override;

	int getMineralAmount() const;

	void storeMinerals(int amount);

};

