#pragma once
#include "GameObject.h"

class DepositStation : public GameObject
{
private:
	bool m_withinDistance;

	int m_storedMinerals;
	float m_stationRadius;

	void sendIneractUIEvent();
	void _draw(const float4x4& matrix) override;
public:
	DepositStation();
	virtual ~DepositStation() = default;

	DirectX::BoundingBox getLocalBoundingBox() const override;
	void update(double dt) override;

	int getMineralAmount() const;

	void storeMinerals(int amount);

};

