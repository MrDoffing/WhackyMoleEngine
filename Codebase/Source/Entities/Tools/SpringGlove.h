#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"
#include "SoundEntity.h"
#include "NetworkUtility.h"
#include "CountDownTimer.h"


class SpringGlove : public GameObject
{
private:
	enum class InternalMessage {
		Init,
		Transform,
		Punch,
		Hit
	};

	enum class State {
		Idle,
		BoxingGlovePunching,
		BoxingGloveRetracting
	};
	State m_state = State::Idle;

	ClientID m_owner = CLIENT_ID_NULL;

	float m_boxingGloveRetractTimer = 0.0f;
	float m_boxingGlovePunchTimer = 0.0f;
	float m_hitCheckTimer = 0.f;
	const float m_hitCheckInterval = 0.2f;

	const float m_boxingGlovePunchDuration = 0.5f;
	const float m_boxingGloveRetractDuration = 0.8f;

	float m_punchCurrentRange = 0.f;
	const float m_punchMaxRange = 1.f;
	const float m_punchKnockback = 10.f;
	const float m_punchDamage = 10.f;
	const float m_punchRadius = 0.25f;
	const float m_springScaleFactor = 1.f / 0.18f; // 0.18 is the lenght of the spring

	bool m_syncMessageReceived = false;
	float3 m_syncPosition;
	DirectX::SimpleMath::Quaternion m_syncRotation;
	const float m_syncInterval = 1.f / 15.f;
	CountdownTimer m_syncTimer{ m_syncInterval, true, true };

	DrawableMesh m_springMesh;
	DrawableMesh m_boxingGloveMesh;

	DrawableMesh m_debugDamageArea;

	SoundEntity m_boxingGlovePunch;
	SoundEntity m_springBoing;

	bool punchHit(float dt);
	void setState(State state);
	float springAnimation(float x);

	void onInternalMessage(int type, DataStream& message) override;
	void _draw(const float4x4& matrix) override;

public:
	SpringGlove();
	~SpringGlove();

	void init(ClientID clientIdOwner);
	void update(float dt) override;
	DirectX::BoundingBox getLocalBoundingBox() const override;
	void punch();
	bool isIdle();
};

