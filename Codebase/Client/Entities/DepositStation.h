#pragma once
#include "GameObject.h"
#include "SpotLight.h"

class DepositStation : public GameObject
{
private:
	bool m_withinDistance;
	std::string m_model;
	float3 m_color;

	int m_storedMinerals;
	float m_stationRadius;

	Spotlight m_spotLight[2]; 

	void initSpotLights();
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

