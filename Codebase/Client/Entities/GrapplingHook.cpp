#include "pch.h"
#include "GrapplingHook.h"
#include "Scene.h"
#include "Graphics.h"
#include "IOHandler.h"

void GrapplingHook::_draw(const float4x4& matrix)
{
	m_rope.draw();
	m_hook.draw();
}

GrapplingHook::HookState GrapplingHook::getHookState() const
{
	return m_hookState;
}

void GrapplingHook::activate()
{
	m_activated = true;
}

void GrapplingHook::retractHook()
{
	// release
	m_hookState = HookState::Hook_Retract;
}

void GrapplingHook::update(double dt)
{
	Scene* scene = getScene();
	if (scene == nullptr)
		return;

	// check if activated this update call
	bool activated = m_activated;
	bool activatedThisCall = m_activated && !m_previousActivation;
	m_previousActivation = m_activated;
	m_activated = false; // reset

	PlayerClient* player = &scene->m_player;

	float4x4 viewMatrix = getMatrix();
	float3 position = getPosition();
	float3 forward = float3::TransformNormal(float3(0, 0, 1), viewMatrix);

	float hookDistance = (m_hookDest - m_hookStart).Length();
	float3 ropeStart = float3::Transform(float3(-0.2f, -0.2f, 0.2f), viewMatrix);

	switch (m_hookState)
	{
	case HookState::Hook_Inactive: {
		// Expects to be deactivated
		if (activatedThisCall) {
			m_hookStart = ropeStart;
			m_hookFactor = 0;
			m_hookState = HookState::Hook_Throw;

			float rayDistance = m_hookMaxDistance;
			float3 intersectionPoint, intersectionNormal;
			if (scene->m_mc.raycast(position, forward, rayDistance, intersectionPoint, intersectionNormal)) {
				m_hookGrab = true;
				m_hookDest = position + forward * (rayDistance - 0.2f);
			}
			else {
				m_hookGrab = false;
				m_hookDest = position + forward * m_hookMaxDistance;
			}
			m_hookForward = m_hookDest - m_hookStart;
			m_hookForward.Normalize();
		}

		m_hook.setPosition(ropeStart);
		m_hook.lookTo(forward);
		m_rope.setPoints(ropeStart, ropeStart);

		break;
	}
	case HookState::Hook_Throw: {
		// Expects to be activated
		if (!activated) {
			retractHook();
		}
		else {
			float hookSpeed = 20;
			m_hookFactor = Clamp<float>(m_hookFactor + (hookSpeed / hookDistance) * dt, 0, 1);
			if (m_hookFactor == 1) {
				if (m_hookGrab)
					m_hookState = HookState::Hook_Grabbed;
				else
					m_hookState = HookState::Hook_Retract;
			}

			float3 hookEnd = Lerp<float3>(m_hookStart, m_hookDest, m_hookFactor);
			m_hook.setPosition(hookEnd);
			m_hook.lookTo(m_hookForward);
			m_rope.setPoints(ropeStart, hookEnd);
		}
		break;
	}
	case HookState::Hook_Grabbed: {
		// Expects to be activated
		if (!activated) {
			retractHook();
		}
		else {
			// throw player
			float3 hookDesiredVelocity = m_hookDest - position;
			float hookLength = hookDesiredVelocity.Length();
			hookDesiredVelocity.Normalize();
			hookDesiredVelocity *= m_hookMaxVelocity;
			float3 playerVelocity = player->getVelocity();
			float3 velDiff = hookDesiredVelocity - playerVelocity;
			//playerVelocity += velDiff * (1 - pow(0.5f, dt));
			float sd = 1.f;
			if (hookLength > m_hookRopeMinLength + sd)
				player->applyForce(velDiff * (1 - pow(0.0001f, dt)));
			else if (hookLength > m_hookRopeMinLength)
				player->applyForce(((hookLength - m_hookRopeMinLength) / sd) * velDiff * (1 - pow(0.0001f, dt)));

			// movement
			float3 hookEnd = Lerp<float3>(m_hookStart, m_hookDest, m_hookFactor);
			m_hook.setPosition(hookEnd);
			m_hook.lookTo(m_hookForward);
			m_rope.setPoints(ropeStart, hookEnd);
		}
		break;
	}
	case HookState::Hook_Retract: {
		float hookSpeed = -20;
		m_hookFactor = Clamp<float>(m_hookFactor + (hookSpeed / hookDistance) * dt, 0, 1);
		if (m_hookFactor == 0) {
			m_hookState = HookState::Hook_Inactive;
		}

		float3 hookEnd = Lerp<float3>(ropeStart, m_hookDest, m_hookFactor);
		m_hook.setPosition(hookEnd);
		m_hook.lookTo(m_hookDest - ropeStart);
		m_rope.setPoints(ropeStart, hookEnd);

		break;
	}
	}
}

GrapplingHook::GrapplingHook() {
	m_hook.load("grapplingHook.fbx");
	m_hook.setScale(0.03f);
}