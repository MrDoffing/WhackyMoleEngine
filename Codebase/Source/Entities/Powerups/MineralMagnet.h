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
		Damage,
		Transform
	};

	struct MineralStealEffect
	{
		std::shared_ptr<PlayerState> player;
		std::shared_ptr<MineralDepositEffect> effect;
	};

	//std::vector<MineralStealEffect> m_stealEffects;

	MagnetState m_currentState = MagnetState::Inactive;
	float3 m_forwardDir;
	float3 m_rightDir;

	float m_range = 4.0f;
	float m_currentCharge = 0.0f;
	float m_chargeSpeed = 1.0f;
	float m_damageRadius = 0.75f;
	float m_pullRadius = 1.0f;

	const float m_mineraldDamage = 10.0f;
	const float m_maxPullForce = 20.0f;
	const float m_desiredMineralSpeed = 5.0f;

	const float m_syncInterval = 1.f / 15.f;
	CountdownTimer m_syncTimer{ m_syncInterval, true, true };
	const float m_fireRate = 0.2f;
	CountdownTimer m_fireTimer{ m_fireRate, true, true };
	const float m_stealMineral = 0.25f;
	CountdownTimer m_stealMineralTimer{ m_stealMineral, true, true };
	const float m_powerupDurration = 8.0f;
	CountdownTimer m_powerEffectTimer{ m_powerupDurration, true, true };

	float3 m_magnetFieldColor = float3(0.2f, 0.2f, 0.8f);
	DrawableMesh m_magnetField;
	DrawableMesh m_magnet;

	SoundEntity m_mineralStolen;
	Sound m_magnetSound;
	float m_minPitch = 0.4f;
	float m_maxPitch = 0.75f;


	void onInternalMessage(int type, DataStream& message) override;
	void _draw(const float4x4& matrix) override;
	void _update(float dt) override;

	int getEffectIndex(const std::shared_ptr<PlayerState>& player);
	float3 getPullDir(const float3& startPos, const float3& endPos, float radius, const float3& shardPos);
	void damageMinerals(const float3& startPos, const float3& endPos, float radius);
	void pullInShards(const float3& startPos, const float3& endPos, float radius, float dt);
	void stealMinerals(const float3& startPos, const float3& endPos, float radius, float dt);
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

