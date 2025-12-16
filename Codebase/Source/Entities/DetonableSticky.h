#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"
#include "AudioController.h"
#include "ParticleSystem.h"
#include "SoundEntity.h"
#include "NetworkUtility.h"

class DetonableSticky : public GameObject
{
private:
	enum class InternalMessage {
		Init,
		Ignite,
		Transform,
		IsHeld,
		Explode
	};

	DrawableMesh m_mesh;
	float3 m_color;

	const float m_meshRadius = 0.5f; // radius of bomb mesh (non-scaled)
	const float m_scale = 0.2f; // internal scale of object

	float3 m_targetPos = float3(0, 0, 0);

	bool m_ignited = false;
	bool m_haveExploded = false;
	bool m_held = false;

	bool m_isAttached = false;
	InstanceID m_attachedToTarget = INSTANCE_ID_NULL;
	float3 m_attachedLocalPosition;
	Quaternion m_attachedLocalRotation;

	float m_blastRadius = 0.f;
	float m_blastForce = 0.f;
	int m_blastDamage = 0;
	const float m_blastDamage_fatal = 3.f / 3;
	const float m_blastDamage_heavy = 2.f / 3;
	const float m_blastDamage_light = 1.f / 3;
	const float m_blastDamage_minProc = 0.2f; // procent of damage & radius & knockback at start of lifetime
	const float m_blastBuildupDuration = 4.f; // time until full blast effect
	float m_blastBuildupTimer = 0.f;
	float m_preAnimX = 0.f;
	bool m_tickFlipBit = false;

	const float m_knockbackStrength = 7.5f; // Knockback force (multiplied with normalized direction)

	// network syncing params
	float3 m_syncPosition; // position received from network (will interpolate)
	DirectX::SimpleMath::Quaternion m_syncRotation; // rotation received from network (will interpolate)
	bool m_syncMessageReceived = false; // true if any transform messages has been received.
	float m_syncTimer = 0.f;
	const float m_syncInterval = 1.f / 15.f;

	// Particles
	std::shared_ptr<ParticleSystem> m_explosionParticles;
	std::shared_ptr<ParticleSystem> m_fuseParticles;
	std::string m_particleName = "explosion_cluster";	

	// Sounds
	SoundEntity m_rubble;
	SoundEntity m_explosionSound;
	SoundEntity m_fuseSound;

	const float m_terrainDamageSoundThreshold = 0.1f;

	void setExplosionParticles();
	void _draw(const float4x4& matrix) override;
	void _update(float dt) override;

	void onInternalMessage(int type, DataStream& message) override;

protected:
	//Network ID of client throwing the bomb
	ClientID m_owner = CLIENT_ID_NULL;

	float getExplosionDamageByDistance(float blastDamage, float blastRadius, float distanceToExplosion) const;

	void InitPhysics();

	void setParticleName(std::string name);
	void setMeshName(std::string name);

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;
	void onCollision(GameObject* object) override;

	void explode();

	void init(ClientID clientIdOwner);
	void ignite();
	void setHeld(bool held);

	bool haveExploded() const;
	void setColor(float3 c);
	float3 getColor() const;

	ClientID getOwner() const;

	DetonableSticky();
	~DetonableSticky();
};