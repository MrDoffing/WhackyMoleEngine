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

	MagnetState m_currentState = MagnetState::Inactive;
	float3 m_forwardDir;
	float3 m_rightDir;

	float m_range = 2.0f;
	float m_radius = 0.2f;

	ClientID m_owner = CLIENT_ID_NULL;

	const float m_syncInterval = 1.f / 15.f;
	CountdownTimer m_syncTimer{ m_syncInterval, true, true };
	
	const float m_fireRate = 0.2f;
	CountdownTimer m_fireTimer{ m_fireRate, true, true };

	DrawableMesh m_magnetField;

	void onInternalMessage(int type, DataStream& message) override;
	void _draw(const float4x4& matrix) override;

	void dealDamage();
	void shoot(double dt);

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

