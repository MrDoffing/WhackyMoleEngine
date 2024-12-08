#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"
#include "SoundEntity.h"
#include "NetworkUtility.h"
#include "CountDownTimer.h"
#include "ParticleSystem.h"

class DrillRocket : public GameObject
{
private:

	enum class InternalMessage {
		Init,
		Activate,
		Deactivate,
		Damage,
		Transform
	};

	ClientID m_owner = CLIENT_ID_NULL;

	bool isIgnited = false;
	const float m_damageRadius = 0.75f;
	const float m_terrainDamageRadius = 1.0f;
	const float m_damage = 30.0f;
	float m_speed = 10.0f;

	DrawableMesh m_drillHead;
	DrawableMesh m_drillBody;

	const std::string m_particleTrailName = "jetpackThruster";
	std::shared_ptr<ParticleSystem> m_trailParticles;

	const float m_syncInterval = 1.f / 15.f;
	CountdownTimer m_syncTimer{ m_syncInterval, true, true };
	const float m_damageTickRate = 0.1f;
	CountdownTimer m_damageTimer{ m_damageTickRate, true, true };
	double m_lifeTime = 10.0f;

	void onInternalMessage(int type, DataStream& message) override;
	void _draw(const float4x4& matrix) override;

	bool withinDamageRadius(const float3& position, float radius);
	void dealDamage();
	void updateMovement(double dt);

public:
	void init(ClientID clientIdOwner);

	DrillRocket();
	~DrillRocket();

	void update(double dt) override;
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void activate();
	void deactivate();
	bool isActive() const;
};

