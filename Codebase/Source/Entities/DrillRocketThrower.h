#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"
#include "SoundEntity.h"
#include "NetworkUtility.h"
#include "CountDownTimer.h"
#include "ParticleSystem.h"
#include "DrillRocket.h"


class DrillRocketThrower : public GameObject
{
private:
	ClientID m_owner = CLIENT_ID_NULL;

	void _draw(const float4x4& matrix) override;

public:
	void init(ClientID clientIdOwner);

	DrillRocketThrower();
	~DrillRocketThrower();

	void update(double dt) override;
	DirectX::BoundingBox getLocalBoundingBox() const override;
	
	void fire();
};

