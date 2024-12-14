#pragma once
#include "PowerupItem.h"
#include "DrillRocket.h"


class DrillRocketThrower : public PowerupItem
{
private:
	void _draw(const float4x4& matrix) override;
	void _update(double dt) override;

public:
	void init(ClientID clientIdOwner);

	DrillRocketThrower();
	~DrillRocketThrower();

	void fire();
};

