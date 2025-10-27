#pragma once
#include "PowerupItem.h"
#include "NuclearBomb.h"

class NuclearBombThrower : public PowerupItem, public GameObject
{
private:
	void _draw(const float4x4& matrix) override;
	void _update(float dt) override;

public:
	void init(ClientID clientIdOwner);

	DirectX::BoundingBox getLocalBoundingBox() const override;
	void onRemove() override;

	NuclearBombThrower();
	~NuclearBombThrower();

	void throwBomb();
};

