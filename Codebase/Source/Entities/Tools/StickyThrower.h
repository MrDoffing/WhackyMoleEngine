#pragma once
#include "ExplosionTool.h"
#include "SoundEntity.h"

class StickyThrower : public ExplosionTool
{
private:
	float m_throwTimer = 0.f;
	const float m_throwCooldown = 1.5f;

	enum class BombState {
		Inactive, // no bomb exists
		Held, // is holding bomb
		Alive // bomb in world but not held
	};
	BombState m_state = BombState::Inactive;
	InstanceID m_heldDynamiteInstanceID = INSTANCE_ID_NULL;

	SoundEntity m_throwSound;

private:
	float3 calcThrowPos() const;
	bool mayThrow() const;
	InstanceID createDynamite() const;
	void updateHeldDynamite(std::shared_ptr<GameObject>& heldDynamite) const;
	void throwDynamite(std::shared_ptr<GameObject>& heldDynamite);
	void explodeDynamite(std::shared_ptr<GameObject>& heldDynamite) const;

	void _draw(const float4x4& matrix) override;
	void _update(double dt) override;

public:
	/* Public ExplosionTool Interface */
	void onEquipped() override {}
	void onUnequipped() override;
	void updateInteraction(double dt) override;
	void reset() override;
	/* ------------------------------ */

	StickyThrower();
};