#pragma once
#include "GameObject.h"

class DepositStation : public GameObject
{
private:
	int m_storedMinerals;
	float m_stationRadius;

	void _draw(const float4x4& matrix) override;
public:
	DepositStation();
	virtual ~DepositStation() = default;

	DirectX::BoundingBox getLocalBoundingBox() const override;
	void update(double dt) override;

	float getStationDepositRadius() const;
	int getMineralAmount() const;

	void storeMinerals(int amount);

};

