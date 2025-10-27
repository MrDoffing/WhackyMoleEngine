#pragma once
#include "PowerupItem.h"
#include "DrillRocket.h"


class DrillRocketThrower : public PowerupItem, public GameObject
{
private:
	void _draw(const float4x4& matrix) override;
	void _update(float dt) override;

	bool m_fired = false;
	bool m_playerAttached = false;

	std::shared_ptr<DrillRocket> m_drillRocket;

	void attachPlayer();
	void detachPlayer();

public:
	void init(ClientID clientIdOwner);
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void onRemove() override;

	DrillRocketThrower();
	~DrillRocketThrower();

	void fire();
	bool playerAttachedToRocket();
};

