#pragma once
#include "ExplosionTool.h"
#include "SoundEntity.h"

class StickyThrower : public ExplosionTool
{
private:
	float m_throwTimer = 0.f;
	const float m_throwCooldown = 0.4f;
	const int m_maxNrOfDynamites = 5;

	enum class BombState {
		Inactive, // no bomb exists
		Held, // is holding bomb
		Alive // bomb in world but not held
	};
	BombState m_state = BombState::Inactive;
	std::vector<InstanceID> m_activeDynamites;
	InstanceID m_heldDynamiteInstanceID = INSTANCE_ID_NULL;
	
	const double m_explosionIntervalTimeOriginal = 0.16;
	const double m_buttonDownExplodeTimeOriginal = 0.8;
	double m_explosionIntervalTime = m_explosionIntervalTimeOriginal;
	double m_buttonDownExplodeTime = m_buttonDownExplodeTimeOriginal;
	double m_buttonDownTimer = 0.0;
	bool m_detonateBombs = false;

	SoundEntity m_throwSound;

private:
	float3 calcThrowPos() const;
	bool mayThrow() const;
	InstanceID createDynamite() const;
	void updateHeldDynamite(std::shared_ptr<GameObject>& heldDynamite) const;
	void throwDynamite(std::shared_ptr<GameObject>& heldDynamite);
	void explodeDynamite(std::shared_ptr<GameObject>& heldDynamite) const;

	void _draw(const float4x4& matrix) override;
	void _update(float dt) override;

public:
	/* Public ExplosionTool Interface */
	void onEquipped() override {}
	void onUnequipped() override;
	void updateInteraction(float dt) override;
	void reset() override;
	/* ------------------------------ */

	StickyThrower();
};