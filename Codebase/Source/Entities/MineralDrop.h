#pragma once
#include "GameObject.h"
#include "NetworkUtility.h"
#include "DrawableMesh.h"
#include "SoundEntity.h"
#include "ParticleSystem.h"

class MineralDrop : public GameObject
{
private:
	enum Message {
		Init
	};
	ClientID m_dropSource = CLIENT_ID_NULL;
	size_t m_minerals = 0; // number of minerals in the drop

	DrawableMesh m_mesh;

	SoundEntity m_sound_pickup;
	SoundEntity m_sound_idle; // to guide players

	std::shared_ptr<ParticleSystem> m_particlesIdle;

	const float PICKUP_RANGE = 1.f;
	const float2 SCALE_RANGE = float2(1.5f, 4.f); // range of scales for the mineral drop
	const float2 MINERAL_SCALE_RANGE = float2(0, 25); // mineral count for scale range

private:
	void _draw(const float4x4& matrix) override;
	void _update(double dt) override;

	void onInternalMessage(int type, DataStream& message) override;

	void updateAnimation(double dt);
	void playPickupSound();

public:
	virtual DirectX::BoundingBox getLocalBoundingBox() const override;
	void onDestruction() override;

	size_t getMineralCount();

	struct InitParams
	{
		size_t minerals = 0;
		ClientID dropSource = CLIENT_ID_NULL;
	};
	void init(const InitParams& params);

	MineralDrop();
};

inline DataStream& operator << (DataStream& packet, const MineralDrop::InitParams& data) {
	packet << data.minerals << data.dropSource;
	return packet;
}
inline DataStream& operator >> (DataStream& packet, MineralDrop::InitParams& data) {
	packet >> data.minerals >> data.dropSource;
	return packet;
}