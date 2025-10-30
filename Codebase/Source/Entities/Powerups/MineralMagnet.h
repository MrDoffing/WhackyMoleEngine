#pragma once
#include "PowerupItem.h"
#include "DrawableMesh.h"
#include "Sound.h"
#include "SoundEntity.h"
#include "CountDownTimer.h"
#include "MineralDepositEffect.h"
#include "PlayerState.h"

class MineralMagnet : public PowerupItem, public GameObject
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
		PlayStealSound,
		Transform
	};

	struct MineralStealEffect
	{
		std::shared_ptr<PlayerState> player;
		std::shared_ptr<MineralDepositEffect> effect;
	};

	MagnetState m_currentState = MagnetState::Inactive;
	float3 m_forwardDir;
	float3 m_rightDir;

	float m_range = 10.0f;
	float m_currentCharge = 0.0f;
	float m_chargeSpeed = 1.0f;
	float m_damageRadius = 1.75f;
	float m_pullRadius = 2.0f;

	const float m_mineraldDamage = 10.0f;
	const float m_maxPullForce = 50.0f;
	const float m_desiredMineralSpeed = 5.0f;

	CountdownTimer m_syncTimer{ 1.f / 15.f, true, true };
	CountdownTimer m_fireTimer{ 0.25f, true, true };
	CountdownTimer m_stealMineralTimer{ 0.1f, true, true };
	CountdownTimer m_powerEffectTimer{ 10.0f, true, true };

	float3 m_magnetFieldColor = float3(0.2f, 0.2f, 0.8f);
	DrawableMesh m_magnetField;
	DrawableMesh m_magnet;

	Sound m_magnetSound;
	float m_minPitch = 0.4f;
	float m_maxPitch = 0.75f;


	void onInternalMessage(int type, DataStream& message) override;
	void _draw(const float4x4& matrix) override;
	void _update(float dt) override;

	void playStealSound(ClientID clientID);
	float3 getPullDir(const float3& startPos, const float3& endPos, float radius, const float3& shardPos);
	void damageMinerals(const float3& startPos, const float3& endPos, float radius);
	void pullInShards(const float3& startPos, const float3& endPos, float radius, float dt);
	void stealMinerals(const float3& startPos, const float3& endPos, float radius);
	float3 shoot(float dt);

public:
	void init(ClientID clientIdOwner);

	DirectX::BoundingBox getLocalBoundingBox() const override;

	MineralMagnet();
	~MineralMagnet();

	bool isActive() const;
	void activate() override;
	void deactivate();
	void stop() override;

	void onRemove() override;

	void setOrientation(const float3& forwardDir, const float3& rightDir);
};

