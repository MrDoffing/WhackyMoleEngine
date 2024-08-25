#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"
#include "AudioController.h"
#include "ParticleSystem.h"
#include "SoundEntity.h"
#include "NetworkUtility.h"
#include "CountDownTimer.h"

// forward declarations
class Mineral;

class MagneticBomb : public GameObject
{
private:
	enum class State {		// Can go Held -> Exploded if not thrown in time.
		Held,
		Projectile,
		Exploded,
		Gather,
	};
	enum class InternalMessage {
		Init,
		Ignite,
		Transform,
		IsHeld,
		Explode
	};

	DrawableMesh m_mesh;
	float3 m_color;

	const float m_meshRadius = 0.12f; // radius of bomb mesh (non-scaled)
	const float m_scale = 0.6f; // internal scale of object

	float3 m_targetPos = float3(0, 0, 0);

	CountdownTimer m_detonationCountDown{ 0.4f };

	float m_flashPoint;
	CountdownTimer m_flashTimer{ 0.15f };	// todo: rework here
	float3 m_flashColor;
	float3 m_currentColor;

	float m_blastRadius = 0.f;
	float m_blastForce = 0.f;
	int m_blastDamage = 20;
	const float m_blastDamage_fatal = 3.f / 3;
	const float m_blastDamage_heavy = 2.f / 3;
	const float m_blastDamage_light = 1.f / 3;

	const float m_knockbackStrength = 0.1f; // Knockback force (multiplied with normalized direction)

	// network syncing params
	float3 m_syncPosition; // position received from network (will interpolate)
	DirectX::SimpleMath::Quaternion m_syncRotation; // rotation received from network (will interpolate)
	bool m_syncMessageReceived = false; // true if any transform messages has been received.
	const float m_syncInterval = 1.f / 15.f;
	CountdownTimer m_syncTimer{ m_syncInterval , true, true };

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
	SoundEntity m_fuseSound;

	// Magnetic stuff
	CountdownTimer m_tickDamageTimer{0.25f, true};
	CountdownTimer m_damageVisualCueTimer{ 0.2f };
	CountdownTimer m_explodingDurationTimer{ 3.f };
	const float m_gatherDurationTime { 3.f };
	std::vector<std::weak_ptr<Mineral>> m_targetMinerals;
	bool m_hasSlowed = false;
	State m_state = State::Held;
	const float m_gatherRadius = 0.3f;

	void setExplosionParticles();
	void _draw(const float4x4& matrix) override;

	void onInternalMessage(int type, DataStream& message) override;
	void updateFlash();
	void seekMinerals();
	void updateMovement(float dt);
	void applyTickDamage();
	void applyPlayerTickDamage();
	float getTickDamage() const;

	void updateHeld(float dt);
	void updateProjectile(float dt);
	void updateExploded(float dt);
	void updateGather(float dt);

	void updateFuse();
	float calcFieldScale() const;
protected:
	//Network ID of client throwing the bomb
	ClientID m_owner = CLIENT_ID_NULL;

	float getExplosionDamageByDistance(float distanceToExplosion) const;
	virtual void explode();

	void InitPhysics();

	void setParticleName(std::string name);
	void setMeshName(std::string name);

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void update(double dt) override;

	void init(ClientID clientIdOwner);
	void ignite(float detonationTime);
	void ignite();
	void setHeld(bool held);

	float getFuseTimer() const;
	float getDetonationTime() const;
	bool getExploded() const;
	void setColor(float3 c);
	float3 getColor() const;

	ClientID getOwner() const;

	MagneticBomb();
	~MagneticBomb();
};

