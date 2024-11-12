#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"
#include "AudioController.h"
#include "ParticleSystem.h"
#include "Sound.h"
#include "NetworkUtility.h"

class LaserCannon : public GameObject
{
private:
	enum LaserState
	{
		Charging,
		Fiering,
		Deactivating,
		Inactive
	};

	enum class InternalMessage {
		Init,
		Activate,
		Deactivate,
		Stop,
		Damage,
		Transform
	};

	LaserState m_currentState = LaserState::Inactive;
	float3 m_forwardDir;
	float3 m_rightDir;

	const float m_activationTime = 2.0f;
	float m_currentActivationTime = 0.0f;

	const float m_deactivationTime = 2.0f;
	float m_currentDeactivationTime = 0.0f;

	const float m_terrainDamageMultiplier = 5.0f;
	const float m_laserRadius = 0.1f;
	float m_currentLaserRadius = 0.0f;
	float m_damage = 5.0f;
	float m_fireRate = 0.1f;
	float m_currentTime = 0.0f;

	float m_syncTimer = 0.f;
	const float m_syncInterval = 1.f / 15.f;

	ClientID m_owner = CLIENT_ID_NULL;

	float3 m_chargeFieldColor = float3(0.2f, 0.2f, 0.8f);
	DrawableMesh m_chargingSphere;
	DrawableMesh m_laser;

	std::shared_ptr<ParticleSystem> m_laserParticles;

	void onInternalMessage(int type, DataStream& message) override;

	bool rayHit(const float3& rayStart, const float3& rayEnd, float laserRadius, const float3& objCenter, float objRadius);
	float3 nearestPoint(const float3& startPos, const float3& endPos, const float3& center, float radius);
	std::vector<float3> generatePointsOnSphere(int numPoints);
	void dealDamage(float3 startPos, float3 endPos, float radius);
	void shoot(double dt);
	void _draw(const float4x4& matrix) override;

public:

	void init(ClientID clientIdOwner);

	LaserCannon();
	~LaserCannon();

	void update(double dt) override;
	DirectX::BoundingBox getLocalBoundingBox() const override;

	bool isActive() const;
	void activate();
	void deactivate();
	void stop();

	void setOrientation(const float3& forwardDir, const float3& rightDir);
};

