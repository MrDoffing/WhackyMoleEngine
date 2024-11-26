#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"
#include "Sound.h"
#include "NetworkUtility.h"
#include "CountDownTimer.h"

class MineralMagnet : public GameObject
{
private:
	enum MagnetState
	{
		Activating,
		Firing,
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

	MagnetState m_currentState = MagnetState::Inactive;
	float3 m_forwardDir;
	float3 m_rightDir;

	float m_range = 4.0f;
	float m_currentCharge = 0.0f;
	float m_chargeSpeed = 1.0f;
	float m_damageRadius = 0.75f;
	float m_pullRadius = 1.0f;

	const float m_mineraldDamage = 10.0f;
	const float m_maxPullForce = 0.5f;
	const float m_desiredMineralSpeed = 5.0f;
	
	ClientID m_owner = CLIENT_ID_NULL;

	const float m_syncInterval = 1.f / 15.f;
	CountdownTimer m_syncTimer{ m_syncInterval, true, true };
	
	const float m_fireRate = 0.2f;
	CountdownTimer m_fireTimer{ m_fireRate, true, true };

	float3 m_magnetFieldColor = float3(0.2f, 0.2f, 0.8f);
	DrawableMesh m_magnetField;
	DrawableMesh m_magnet;

	Sound m_magnetSound;
	float m_minPitch = 0.4f;
	float m_maxPitch = 0.75f;


	void onInternalMessage(int type, DataStream& message) override;
	void _draw(const float4x4& matrix) override;

	float3 getPullDir(const float3& startPos, const float3& endPos, float radius, const float3& shardPos);
	void damageMinerals(const float3& startPos, const float3& endPos, float radius);
	void pullInShards(const float3& startPos, const float3& endPos, float radius, double dt);
	float3 shoot(double dt);

public:
	void init(ClientID clientIdOwner);

	MineralMagnet();
	~MineralMagnet();

	void update(double dt) override;
	DirectX::BoundingBox getLocalBoundingBox() const override;

	bool isActive() const;
	void activate();
	void deactivate();
	void stop();

	void setOrientation(const float3& forwardDir, const float3& rightDir);
};

