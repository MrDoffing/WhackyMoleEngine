#pragma once
#include "ExplosionTool.h"
#include "SoundEntity.h"
#include "CountDownTimer.h"

class MagneticThrower : public ExplosionTool
{
private:
	CooldownTimer m_throwCooldown{1.0};
	InstanceID m_heldDynamiteInstanceID = INSTANCE_ID_NULL;
	bool m_heldIgnited = false;
	SoundEntity m_throwSound;
public:
	float3 calcThrowPos() const;
	bool mayThrow() const;
	InstanceID createDynamite() const;
	void updateHeldDynamite(std::shared_ptr<GameObject>& heldDynamite) const;
	void throwDynamite(std::shared_ptr<GameObject>& heldDynamite);
	void igniteDynamite(std::shared_ptr<GameObject>& heldDynamite);

	void _draw(const float4x4& matrix) override;
	void _update(double dt) override;

	/* Public ExplosionTool Interface */
	void onEquipped() override {}
	void onUnequipped() override;
	void updateInteraction(double dt) override;
	void reset() override;
	/* ------------------------------ */

	MagneticThrower();
};

