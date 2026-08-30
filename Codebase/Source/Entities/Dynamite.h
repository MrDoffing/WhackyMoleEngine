#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"
#include "AudioController.h"
#include "ParticleSystem.h"
#include "SoundEntity.h"
#include "NetworkUtility.h"

class Dynamite : public GameObject
{
public:
	enum class BombType {
		Bomb,
		Cluster,
		ClusterChild,
		BombUpgradeBase,
		BombUpgrade1,
		BombUpgrade2,
		BombUpgrade3,
	};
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
	float3 m_flashColor;
	float3 m_currentColor;

	const float m_meshRadius = 0.12f; // radius of bomb mesh (non-scaled)
	const float m_scale = 0.6f; // internal scale of object

	float3 m_targetPos = float3(0, 0, 0);

	bool m_ignited;
	bool m_explosionLeadInStarted = false;
	bool m_haveExploded;
	bool m_held;
	float m_detonationCountDown;
	float m_detonationTime;

	bool m_flashingWarningColor;
	float m_flashTime;
	float m_curFlashTime;
	float m_flashPoint;

	float m_blastRadius = 0.f;
	float m_blastForce = 0.f;
	int m_blastDamage = 0;
	const float m_blastDamage_fatal = 3.f / 3;
	const float m_blastDamage_heavy = 2.f / 3;
	const float m_blastDamage_light = 1.f / 3;

	const float m_knockbackStrength = 10.0f; // Knockback force (multiplied with normalized direction)

	// network syncing params
	float3 m_syncPosition; // position received from network (will interpolate)
	DirectX::SimpleMath::Quaternion m_syncRotation; // rotation received from network (will interpolate)
	bool m_syncMessageReceived = false; // true if any transform messages has been received.
	float m_syncTimer = 0.f;
	const float m_syncInterval = 1.f / 15.f;

	// Particles
	std::shared_ptr<ParticleSystem> m_explosionParticles;
	std::shared_ptr<ParticleSystem> m_fuseParticles;
	std::string m_particleName = "explosionV2";

	// fuse
	DrawableMesh m_fuse;
	const float3 m_fuseOffset = float3(0, 0.135f, 0) * m_scale;
	const float3 m_fuseOffset2 = float3(0, 0.028f, 0) * m_scale;
	const DirectX::SimpleMath::Quaternion m_fuseRotOffset = DirectX::SimpleMath::Quaternion::CreateFromAxisAngle(float3(0, 0, 1), 54.5f / 180.f * float(M_PI));
	const float3 m_fuseTipOffset = float3(0.0895f, 0.195f, 0.01f) - m_fuseOffset / m_scale;

	// Sounds
	SoundEntity m_explosionSound;
	SoundEntity m_rubble;
	SoundEntity m_fuseStartSound;
	SoundEntity m_fuseSound;
	SoundEntity m_fuseEndSound;
	SoundEntity m_bounceSound;

	float m_bouncCurrentColdown = 0.0f;
	const float m_bouncSoundColdown = 0.1f;
	const float m_terrainDamageSoundThreshold = 0.1f;

	void setExplosionParticles();
	void _draw(const float4x4& matrix) override;
	void _update(float dt) override;

	void onInternalMessage(int type, DataStream& message) override;
	void onCollision(GameObject* object) override;

protected:
	//Network ID of client throwing the bomb
	ClientID m_owner = CLIENT_ID_NULL;

	float getExplosionDamageByDistance(float damageRadius, float distanceToExplosion) const;
	virtual void explode();

	void InitPhysics();

	void setParticleName(std::string name);
	void setMeshName(std::string name);

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void init(ClientID clientIdOwner, BombType type);
	void ignite(float detonationTime);
	bool isIgnited() const;
	void setHeld(bool held);

	float getFuseTimer() const;
	float getDetonationTime();
	bool haveExploded() const;
	void setColor(float3 c);
	float3 getColor() const;

	virtual bool isClusterBomb() { return false; }

	ClientID getOwner() const;

	Dynamite();
	~Dynamite();
};

