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
public:
	enum class State {		// Can go Idle -> Exploded if not thrown in time.
		Idle,
		Ignited,
		Exploded,
		Gather,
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

	const float m_meshRadius = 0.12f; // radius of bomb mesh (non-scaled) for physics
	const float m_scale = 0.6f; // internal scale of object
	float m_holdFieldTime = 0.f;
	float3 m_targetPos = float3(0, 0, 0);


	float m_flashPoint;
	CountdownTimer m_flashTimer{ 0.15f };	// todo: rework here
	float3 m_flashColor;
	float3 m_currentColor;

	float m_blastRadius = 1.f;
	int m_blastDamage = 20;

	const float m_knockbackStrength = 0.1f; // Knockback force (multiplied with normalized direction)

	// network syncing params
	float3 m_syncPosition; // position received from network (will interpolate)
	DirectX::SimpleMath::Quaternion m_syncRotation; // rotation received from network (will interpolate)
	bool m_syncMessageReceived = false; // true if any transform messages has been received.
	const float m_syncInterval = 1.f / 15.f;
	CountdownTimer m_syncTimer{ m_syncInterval , true, true };

	// Sounds
	SoundEntity m_explosionSound;
	//SoundEntity m_fuseSound;

	// State durations
	float m_detonationCountdown{ 0.4f };
	const float m_explodingDuration{ 3.f };
	const float m_gatherDuration{ 3.f };

	// Magnetic stuff
	CountdownTimer m_stateTimer;
	CountdownTimer m_tickDamageTimer{ 0.25f, true };
	CountdownTimer m_damageVisualCueTimer{ 0.2f };
	State m_state = State::Idle;
	const float m_gatherRadius = 0.3f;
	std::vector<std::weak_ptr<Mineral>> m_targetMinerals;
	float3 m_colorFromMinerals = {};
	int m_nrColorFromMinerals = 0;

	void _draw(const float4x4& matrix) override;

	void onInternalMessage(int type, DataStream& message) override;
	void updateFlash();
	void seekMinerals();
	void updateMovement(float dt);
	void applyTickDamage();
	void applyPlayerTickDamage();
	float getTickDamage() const;

	void updateIdle(float dt);
	void updateIgnited(float dt);
	void updateExploded(float dt);
	void updateGather(float dt);

	float calcFieldScale() const;
	float3 calcColor();
protected:
	//Network ID of client throwing the bomb
	ClientID m_owner = CLIENT_ID_NULL;

	virtual void explode();

	void InitPhysics();

	void setMeshName(std::string name);

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void update(double dt) override;

	void init(ClientID clientIdOwner);
	void ignite(float detonationTime);
	void ignite();
	void setHeld(bool held);
	State getState() const;
	float getFuseTimer() const;
	float getDetonationTime() const;
	bool getExploded() const;
	void setColor(float3 c);
	float3 getColor() const;

	ClientID getOwner() const;

	MagneticBomb();
	~MagneticBomb() = default;
};

