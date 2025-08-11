#pragma once
#include "ExplosionTool.h"
#include "SoundEntity.h"

class DynamiteThrower : public ExplosionTool
{
private:
	float m_throwTimer = 0.f;
	const float m_throwCooldown = 1.f;

	const float m_fuseTime = 1.5f; // time for dynamite to explode

	InstanceID m_heldDynamiteInstanceID = INSTANCE_ID_NULL;
	bool m_heldIgnited = false;

	SoundEntity m_throwSound;

private:
	float3 calcThrowPos() const;
	bool mayThrow() const;
	InstanceID createDynamite();
	void updateHeldDynamite(std::shared_ptr<GameObject>& heldDynamite) const;
	void throwDynamite(std::shared_ptr<GameObject>& heldDynamite);
	void igniteDynamite(std::shared_ptr<GameObject>& heldDynamite);

	void _draw(const float4x4& matrix) override;
	void _update(double dt) override;

public:
	/* Public ExplosionTool Interface */
	void onEquipped() override {}
	void onUnequipped() override;
	void updateInteraction(double dt) override;
	void reset() override;
	/* ------------------------------ */

	DynamiteThrower();
};