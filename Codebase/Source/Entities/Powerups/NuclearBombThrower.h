#pragma once
#include "PowerupItem.h"
#include "NuclearBomb.h"

class NuclearBombThrower : public PowerupItem
{
private:
	void _draw(const float4x4& matrix) override;
	void _update(double dt) override;

public:
	void init(ClientID clientIdOwner);

	NuclearBombThrower();
	~NuclearBombThrower();

	void throwBomb();
};

