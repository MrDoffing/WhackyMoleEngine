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
	const float m_damageRadius = 0.5f;
	const float m_terrainDamageRadius = 1.0f;
	const float m_damage = 30.0f;
	const float m_maxSpeed = 5.0f;
	float m_currentSpeed = 0.0f;

	const float m_chargUpTime = 3.0f;
	float m_currentChargeUpTime = 0.0f;
	const float m_startScale = 0.1f;

	DrawableMesh m_drillHead;
	DrawableMesh m_drillBody;

	SoundEntity m_rockHit;
	Sound m_drillSound;
	const float m_rockHitSoundThreshold = 0.1f;

	const std::string m_particleTrailName = "jetpackThruster";
	std::shared_ptr<ParticleSystem> m_trailParticles;

	float3 m_syncPosition; // position received from network (will interpolate)
	DirectX::SimpleMath::Quaternion m_syncRotation; // rotation received from network (will interpolate)
	float3 m_syncScale; // scale received from network (will interpolate)
	bool m_syncMessageReceived = false; // true if any transform messages has been received.
	const float m_syncInterval = 1.f / 15.f;
	CountdownTimer m_syncTimer{ m_syncInterval, true, true };

	const float m_damageTickRate = 0.1f;
	CountdownTimer m_damageTimer{ m_damageTickRate, true, true };
	//float m_lifeTime = 10.0f;
	float m_lifeTime = 5.0f;

	void onInternalMessage(int type, DataStream& message) override;
	void _draw(const float4x4& matrix) override;

	bool withinDamageRadius(const float3& position, float radius);
	void dealDamage();
	void updateMovement(float dt);
	void updateChargeUp(float dt);

public:
	void init(ClientID clientIdOwner);

	DrillRocket();
	~DrillRocket();

	void update(float dt) override;
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void activate();
	void deactivate();
	bool isActive() const;
};

