#pragma once
#include "MovementTool.h"
#include "GrapplingHook.h"

class GrappleTool : public MovementTool {
private:
	GrapplingHook m_grapple;

	const float m_dashForce = 4.f;

private:
	void _draw(const float4x4& matrix) override;
	void _update(double dt) override;

public:
	/* Public MovementTool Interface */
	void updateInteraction(double dt) override;
	void reset() override;
	bool isMovementActive() const override;
	/* ------------------------------ */

	GrappleTool(CharacterController& controller, PlayerState& playerState);
};