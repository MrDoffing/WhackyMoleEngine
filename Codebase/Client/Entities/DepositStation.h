#pragma once
#include "GameObject.h"

class DepositStation : public GameObject
{
private:
	void _draw(const float4x4& matrix) override;
public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	DepositStation();
};

