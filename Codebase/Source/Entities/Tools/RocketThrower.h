#pragma once
#include "ExplosionTool.h"

class RocketThrower : public ExplosionTool
{
private:
	float m_throwTimer = 0.f;
	const float m_throwCooldown = 2.f;

private:
	float4x4 calcThrowPosOffset() const;
	float4x4 calcHandMatrix() const;
	void _draw(const float4x4& matrix) override;
	void _update(double dt) override;

	bool mayFire() const;

public:
	/* Public ExplosionTool Interface */
	void onEquipped() override {}
	void onUnequipped() override {}
	void updateInteraction(double dt) override;
	void reset() override;
	/* ------------------------------ */

	RocketThrower();
};