#include "pch.h"
#include "GrapplingHook.h"
#include "Scene.h"
#include "Graphics.h"
#include "IOHandler.h"

void GrapplingHook::_draw(const float4x4& matrix)
{
	m_rope.draw();
	if (m_hookState == HookState::Hook_Inactive) 
	{
		m_viewHook.setPosition(m_hook.getPosition());
		m_viewHook.setRotation(m_hook.getRotation());
		m_viewHook.setScale(m_hook.getScale());
		m_viewHook.draw();
	}
	else
		m_hook.draw();
}

GrapplingHook::HookState GrapplingHook::getHookState() const
{
	return m_hookState;
}

float GrapplingHook::getCooldown() const
{
	return m_hookCooldown / m_hookMaxCooldown;
}

bool GrapplingHook::getHookGrabability() const
{
	return m_hookGrabability;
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
	AudioController* AO = AudioController::getInstance();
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
	float3 ropeStart = float3::Transform(m_hookLocalBasePosition, viewMatrix);

	switch (m_hookState)
	{
	case HookState::Hook_Inactive:
	{
		// raycast terrain
		float rayDistance = m_hookMaxDistance;
		float3 intersectionPoint, intersectionNormal;

		if (!m_enemy)
			m_hookGrabability = scene->m_mc.raycast(position, forward, rayDistance, intersectionPoint, intersectionNormal);
		else
			m_hookGrabability = scene->m_mc.raycast(m_startPos, m_startDir, rayDistance, intersectionPoint, intersectionNormal);

		// Expects to be deactivated
		if (activatedThisCall && m_hookCooldown == 0)
		{
			if (m_enemy)
			{
				//If grapplinghook belongs to enemy, use network values for start position
				position = m_startPos;
				forward = m_startDir;
			}
			else
			{
				//If not an enemy, set start postitions for sending event to server
				m_startPos = position;
				m_startDir = forward;
			}

			m_reelInSoundID = AO->play("reel", false, true);
			AO->fadeIn(m_reelInSoundID, 0.238f);

			m_hook.setScale(m_hookBaseScale); // ensure scale is correct on hook
			m_hookStart = ropeStart; // set start location
			m_hookFactor = 0; // reset animation
			m_hookState = HookState::Hook_Throw; // change state
			m_hookCooldown = m_hookMaxCooldown; // apply cooldown
			if (m_hookGrabability)
			{
				// terrain hit
				m_hookGrab = true; // will grab (at end of animation cycle)
				m_hookDest = intersectionPoint + m_hookAgainstWallOffset * intersectionNormal;
				m_hookGrabNormal = -intersectionNormal;
			}
			else
			{
				// terrain miss
				m_hookGrab = false; // will not grab
				m_hookDest = position + forward * m_hookMaxDistance;
				m_hookGrabNormal = m_hookDest - m_hookStart;
				m_hookGrabNormal.Normalize();
			}
			m_hookForward = m_hookDest - m_hookStart;
			m_hookForward.Normalize();
		}
		else
		{
			m_hookCooldown = Clamp<float>(m_hookCooldown - (float)dt, 0, 1); // reduce cooldown when inactive
			m_hook.setScale(m_hookBaseScale * (1 - getCooldown()));
		}

		// transform to player view
		m_hook.setPosition(ropeStart);
		m_hook.lookTo(forward);
		m_rope.setPoints(ropeStart, ropeStart);

		break;
	}
	case HookState::Hook_Throw:
	{
		// Expects to be activated
		if (!activated)
		{
			retractHook();
		}
		else
		{
			m_hookFactor = Clamp<float>(m_hookFactor + (m_hookThrowSpeed / hookDistance) * (float)dt, 0, 1); // update animation
			if (m_hookFactor == 1)
			{
				if (m_hookGrab)
				{
					m_hookState = HookState::Hook_Grabbed;
					m_hookHitSoundID = AO->play("hook", false);
					AO->setPosition(m_hookHitSoundID, m_hook.getPosition());
					//AO->scaleVolumeByDistance(m_hookHitSoundID, DirectX::SimpleMath::Vector3::Distance(getScene()->m_player.getPosition(), m_hook.getPosition()), 1.0f, 10.f); //DirectX::SimpleMath::Vector3::Distance(scene->m_player.getPosition(), explosionPosition);
				}
				else
				{
					m_hookState = HookState::Hook_Retract;
				}
			}

			// transform to fit animation
			float3 hookEnd = Lerp<float3>(m_hookStart, m_hookDest, m_hookFactor); // interpolate position by animation factor (go to target destination)
			m_hook.setPosition(hookEnd);
			m_rope.setPoints(ropeStart, hookEnd);
			// animate rotation
			float rotAnimThreshold = 0.75f;
			if (m_hookFactor <= rotAnimThreshold)
				m_hook.lookTo(m_hookForward);
			else
			{
				float3 direction = Lerp<float3>(m_hookForward, m_hookGrabNormal, (m_hookFactor - rotAnimThreshold) / (1 - rotAnimThreshold));
				m_hook.lookTo(direction);
			}
		}
		break;
	}
	case HookState::Hook_Grabbed:
	{
		// Expects to be activated
		if (!activated)
		{
			retractHook();
		}
		else
		{
			//Pitch sound for reeling in the hook
			//AO->scaleVolumeByDistance(m_reelInSoundID, DirectX::SimpleMath::Vector3::Distance(getScene()->m_player.getPosition(), this->getPosition()), 1.0, 15.f);
			AO->setPosition(m_reelInSoundID, this->getPosition());
			//float pitch = Map(player->getVelocity().Length() / m_hookMaxVelocity, 0, 1, -1, 1);
			float pitch = Map(player->getVelocity().Length() / m_hookMaxVelocity, 0.0f, 1.0f, 0.5f, 1.0f);
			AO->setPitch(m_reelInSoundID, pitch);
			// throw player
			if (m_applyForce)
			{
				float3 hookDesiredVelocity = m_hookDest - position;
				float hookLength = hookDesiredVelocity.Length();
				hookDesiredVelocity.Normalize();
				hookDesiredVelocity *= m_hookMaxVelocity;
				float3 playerVelocity = player->getVelocity();
				float3 velDiff = hookDesiredVelocity - playerVelocity;
				float falloff = m_hookForceFalloffDistance;
				if (hookLength > m_hookRopeMinLength + falloff)
					player->applyForce(velDiff * (float)(1 - pow(m_pullAcceleration, dt))); // full force
				else if (hookLength > m_hookRopeMinLength)
					player->applyForce(((hookLength - m_hookRopeMinLength) / falloff) * velDiff * (1 - (float)pow(m_pullAcceleration, dt))); // smooth force
			}

			// transform to fit grabbed location
			m_hook.setPosition(m_hookDest);
			m_hook.lookTo(m_hookGrabNormal);
			m_rope.setPoints(ropeStart, m_hookDest);
		}
		break;
	}
	case HookState::Hook_Retract:
	{
		AudioController::getInstance()->stop(m_reelInSoundID);
		m_hookFactor = Clamp<float>(m_hookFactor + (m_hookRetractSpeed / hookDistance) * (float)dt, 0, 1); // update animation
		if (m_hookFactor == 0)
		{
			m_hookState = HookState::Hook_Inactive;
		}

		// transform to fit animation
		float3 hookEnd = Lerp<float3>(ropeStart, m_hookDest, m_hookFactor); // interpolate position by animation factor (return to base position)
		m_hook.setPosition(hookEnd);
		m_hook.lookTo(m_hookDest - ropeStart);
		m_rope.setPoints(ropeStart, hookEnd);

		break;
	}
	}

	if (!m_enemy)
	{
		if (m_hookState != HookState::Hook_Inactive)
			Client::getInstance()->startGrapple(true, m_startPos, m_startDir);
		else
			Client::getInstance()->stopGrapple(true);
	}
}

void GrapplingHook::reset()
{
	m_hook.setScale(m_hookBaseScale);
	m_hookFactor = 0;
	m_hookCooldown = 0;
	m_hookState = Hook_Inactive;
	m_previousActivation = false;
	m_activated = false;
}

void GrapplingHook::usePullForce(bool state)
{
	m_applyForce = state;
}

void GrapplingHook::setEnemy()
{
	m_enemy = true;
	usePullForce(false);
}

void GrapplingHook::setStartData(float3 pos, float3 dir)
{
	m_startPos = pos;
	m_startDir = dir;
}

GrapplingHook::GrapplingHook()
{
	m_hook.load("grapplingHook.fbx");
	m_hook.setScale(0.03f);
	m_viewHook.load("grapplingHook.fbx");
}