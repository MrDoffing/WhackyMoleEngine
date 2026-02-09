#pragma once
#include "gameobject.h"
#include "DrawableMesh.h"
#include "SoundEntity.h"
#include "ParticleSystem.h"

class ShovelHook : public GameObject
{
private:
	enum Message {
		Init,
		Return,
		Destroy,
	};

	DrawableMesh m_mesh;

	float3 m_color = float3::One;

	float m_rotZ = 0.f;
	float3 m_velocity;
	float m_gravity = 20.f;
	float m_speedReturn = 12.f;

	bool m_isReturning = false;

	const float m_damageOnThrowHit = 20.f;
	const float m_destructionRadius = 0.6f;
	const float m_pullStrength = 6.f;

	float m_despawnTimer = 0.f; // seconds until object is destroyed
	const float m_despawnDuration = 5.f;

	GameObject* m_source = nullptr;

	ClientID m_clientId = CLIENT_ID_NULL; // owner

	struct LineParticle {
		float3 position;
		float lifetime;
	};
	std::vector<LineParticle> m_linesParticles;
	const float m_lineSpawnRate = 100.f; // x per sec
	float m_spawnTimer = 0.f;
	const float m_lineLifetime = 0.25f;

	// Sounds
	SoundEntity m_sound_hit;
	SoundEntity m_sound_hitmarker;
	SoundEntity m_sound_throw;

	// Particles
	std::shared_ptr<ParticleSystem> m_diggingParticles;

	float3 getPickHeadPos() {
		return float3::Transform(float3(0.f, 0.f, 0.f), m_mesh.getMatrix() * getMatrix());
	}
	float3 getSourcePosition() const {
		return m_source ? m_source->getPosition() : getPosition();
	}

	void onReturn();

	void checkCollision(float3 movement);

	void destroySphere(float3 position, float radius);

private:
	void _draw(const float4x4& matrix) override;
	void _update(float dt) override;

	void onInternalMessage(int type, DataStream& message) override;

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void onCollision(GameObject* object) override;

	void onInitilization() override;
	void init(float3 pos, float3 velocity, float3 color, ClientID ownerId);

	ShovelHook();
};