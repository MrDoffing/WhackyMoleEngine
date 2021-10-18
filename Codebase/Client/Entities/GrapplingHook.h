#pragma once
#include "GrapplingRope.h"
#include "SceneItem.h"

class GrapplingHook : public DrawableObject, public SceneItem
{
public:
	enum HookState {
		Hook_Inactive = 0,
		Hook_Throw = 1,
		Hook_Grabbed = 2,
		Hook_Retract = 3
	};
private:
	GrapplingRope m_rope;
	DrawableMesh m_hook;
	float m_hookFactor = 0; // animation factor [0, 1]
	const float m_hookMaxDistance = 5;
	const float m_hookMaxVelocity = 7;
	const float m_hookRopeMinLength = 0.5f;
	bool m_hookGrab = false;
	HookState m_hookState = Hook_Inactive;
	float3 m_hookStart, m_hookForward;
	float3 m_hookDest;

	bool m_previousActivation = false;
	bool m_activated = false;

private:
	void _draw(const float4x4& matrix);
public:
	HookState getHookState() const;

	void activate();
	void retractHook();
	void update(double dt);

	GrapplingHook();
};

