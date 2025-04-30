#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"
#include "AudioController.h"
#include "SoundEntity.h"
#include "ParticleSystem.h"
#include "NetworkUtility.h"
#include "PointLight.h"
#include "ECS_Components.h"

class Rocket : public GameObject, public TagInterface_Reflectable
{
private:
	enum class InternalMessage {
		Init,
		Transform,
		Explode,
		Reflect,
		ChangeOwner,
	};

	bool m_isInitialized = false;
	ClientID m_owner = CLIENT_ID_NULL;

	const std::string m_meshName = "Firework.fbx";
	DrawableMesh m_mesh;

	// Explosion params
	float m_blastRadius = 0.f;
	float m_blastForce = 0.f;
	int m_blastDamage = 0;
	const float m_blastDamage_fatal = 3.f / 3;
	const float m_blastDamage_heavy = 2.f / 3;
	const float m_blastDamage_light = 1.f / 3;

	const float m_knockbackStrength = 2.0f; // Knockback force (multiplied with normalized direction)

	const float m_rocketRadius = 0.1f; // radius of rocket
	const float m_rocketLength = 0.3f; // length of rocket

	const std::string m_particleName = "explosionV2";
	std::shared_ptr<ParticleSystem> m_explosionParticles;
	const std::string m_particleTrailName = "rocketTrail";
	std::shared_ptr<ParticleSystem> m_trailParticles;

	SoundEntity m_explosionSound;
	SoundEntity m_flyingSound;

	// network syncing params
	float m_syncTimer = 0.f;
	const float m_syncInterval = 1.f / 15.f;

	bool m_explodeEventReceived = false;

	// Light
	const float m_lightIntensity = 0.25f;
	const float3 m_lightColor = float3(1.f, 1.f, 0.f);
	PointLight m_light;

	// Movement
	const float m_velocitySpeed = 7.f;
	const float m_mass = 100.f;
	float3 m_startPos;
	float3 m_pathPosition;
	float3 m_startDir;
	float m_flyPathAcc = 0.f;
	float m_flyPathArcOffset = 0.f; // offset path func timer to produce random paths (not on forward axis).
	const float m_flyArcSporadity = 2.8f; // path pattern speed
	const float m_flyArcRadius = 0.12f; // path pattern radius
	const float m_flyArcSporadityFadeInPower = 2.f; // how quickly arc goes from zero to full sporadity

	/* HOMING PARAMETERS */
	const float m_homingParam_locking_maxDist = 10.f;
	const float m_homingParam_locking_maxAngle = DegreeToRadian(30.f);
	const float m_homingParam_steeringAngle = DegreeToRadian(35.f); // angle per seconds
	const float m_homingParam_targeting_distFactor = 1.f;
	const float m_homingParam_targeting_angleFactor = 10.f;

private:
	void onInternalMessage(int type, DataStream& message) override;

	void _draw(const float4x4& matrix) override;
	void _update(double dt) override;

	void InitPhysics();
	void initParams(float flyPathArcOffset);

	void updateMovement(double dt);

	float getExplosionDamageByDistance(float distanceToExplosion) const;

	void createExplosionParticles();
	void explode();

	void onCollision(GameObject* object) override;

	float3 calcLocalPath(float t) const;

	void onReflect(float3 sourcePosition, ClientID ownerId) override;

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void init(ClientID clientIdOwner);

	Rocket();
	~Rocket();
};