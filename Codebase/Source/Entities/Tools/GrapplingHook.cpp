#include "pch.h"
#include "GrapplingHook.h"
#include "Scene.h"
#include "Graphics.h"
#include "IOHandler.h"
#include "GamePadHandler.h"
#include "ImpenetrableBox.h"
#include "DepositStation.h"

bool GrapplingHook::raycastWorld(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPoint, float3& intersectionNormal)
{
	Scene* scene = getScene();
	if (scene == nullptr)
		return false;

	bool collision = false;

	// terrain
	collision |= scene->m_mc->raycast(rayPosition, rayDirection, distance, intersectionPoint, intersectionNormal);

	// bedrock
	const std::vector<std::shared_ptr<ImpenetrableBox>>& boxes = *scene->getGameObjects<ImpenetrableBox>();
	for (size_t i = 0; i < boxes.size(); i++)
		collision |= boxes[i]->raycast(rayPosition, rayDirection, distance, intersectionPoint, intersectionNormal);

	// deposit stations
	const std::vector<std::shared_ptr<DepositStation>>& stations = *scene->getGameObjects<DepositStation>();
	for (size_t i = 0; i < stations.size(); i++)
		collision |= stations[i]->raycast(rayPosition, rayDirection, distance, intersectionPoint, intersectionNormal);

	return collision;
}

void GrapplingHook::decreaseHookCooldown(double dt)
{
	// update hook cooldown
	if (m_grapplingCharges < m_grapplingMaxCharges)
	{
		m_hookCooldown -= (float)dt; // decrease cooldown timer
		if (m_hookCooldown <= 0)
		{
			// gain charge
			m_grapplingCharges++;
			if (m_grapplingCharges < m_grapplingMaxCharges)
				m_hookCooldown += m_hookMaxCooldown;
		}
		m_hookCooldown = Clamp<float>(m_hookCooldown, 0, m_hookMaxCooldown);
	}
}

void GrapplingHook::_draw(const float4x4& matrix)
{
	m_rope.draw();

	//m_hookAnim.setRenderingSpace(m_enemy || m_hookState != HookState::Hook_Inactive ?
	//	DrawableMesh::RenderingSpace::WorldSpace :
	//	DrawableMesh::RenderingSpace::ViewSpace | DrawableMesh::RenderingSpace::WorldSpace);
	m_hookAnim.draw();
}

void GrapplingHook::setLocalHookBasePosition(float3 pos)
{
	m_hookLocalBasePosition = pos;
}

GrapplingHook::HookState GrapplingHook::getHookState() const
{
	return m_hookState;
}

float GrapplingHook::getCooldown() const
{
	return m_hookCooldown / m_hookMaxCooldown;
}

int GrapplingHook::getRemainingCharges() const
{
	return m_grapplingCharges;
}

bool GrapplingHook::getHookGrabability() const
{
	return m_hookGrabability;
}

float3 GrapplingHook::getHookDestination() const
{
	return m_hookDest;
}

void GrapplingHook::activate()
{
	m_activated = true;
}

void GrapplingHook::retractHook()
{
	// release
	m_hookState = HookState::Hook_Retract;
	m_ignoreActivation = true;

	float remainingHookDist = (m_hookDest - m_hookStart).Length() * m_hookFactor;
	float hookAnimDuration = remainingHookDist / abs(m_hookRetractSpeed);
	m_hookAnim.setAnimation(HookAnimId::Return, 1.f / hookAnimDuration);

	m_hookRelease.setPosition(this->getPosition());
	m_hookRelease.play();
	m_hookFly.setPosition(this->getPosition());
	m_hookFly.play();
}

void GrapplingHook::update(double dt)
{
	AudioController* ac = AudioController::getInstance();
	Scene* scene = getScene();
	if (scene == nullptr)
		return;

	// check if activated this update call
	bool activated = m_activated;
	bool activatedThisCall = m_activated && !m_previousActivation;
	if (activatedThisCall)
		m_ignoreActivation = false;
	m_previousActivation = m_activated;
	m_activated = false; // reset

	float4x4 viewMatrix = getMatrix();
	float3 position = getPosition();
	float3 forward = float3::TransformNormal(float3(0, 0, 1), viewMatrix);

	float hookDistance = (m_hookDest - m_hookStart).Length();
	float3 ropeStart = float3::Transform(m_hookLocalBasePosition, viewMatrix);

	switch (m_hookState)
	{
	case HookState::Hook_Inactive:
	{
		if (!m_enemy)
			GP::getInstance()->stopGrappleVibration();

		// raycast terrain
		float rayDistance = m_hookMaxDistance;
		float3 intersectionPoint, intersectionNormal;

		if (!m_enemy)
			m_hookGrabability = raycastWorld(position, forward, rayDistance, intersectionPoint, intersectionNormal);
		else
			m_hookGrabability = raycastWorld(m_startPos, m_startDir, rayDistance, intersectionPoint, intersectionNormal);

		// Expects to be deactivated
		if (activated && !m_ignoreActivation && m_grapplingCharges > 0)
		{
			if (m_enemy)
			{
				//If grapplinghook belongs to enemy, use network values for start position
				position = m_startPos;
				forward = m_startDir;
			}

			m_reelInSound.fadeIn(0.238);
			m_reelInSound.setPosition(position + forward * 0.1f);
			m_reelInSound.play(true);
			m_hookShootSound.setPosition(position + forward * 0.1f);
			m_hookShootSound.play();
			m_hookFly.setPosition(position + forward * 0.1f);
			m_hookFly.play();

			m_hookStart = ropeStart; // set start location
			m_hookFactor = 0; // reset animation
			m_hookState = HookState::Hook_Throw; // change state

			if (!m_hookGrabability && !m_enemy) {
				// find alternative hook point
				// search cone
				const float coneAngle = 10.f * (DirectX::XM_PI / 180.f);
				const int samples = 25;
				float shortestAngle = coneAngle;
				float3 sampleBaseForward = forward;
				for (size_t i = 0; i < samples; i++)
				{
					float angleRot = sqrt(RandomFloat(0, 1)) * coneAngle; // sqrt is to spread out the points. Otherwise they will be tight to the middle of cone.
					float3 sampleRayRight = Normalize(sampleBaseForward.Cross(float3::Up));
					float3 sampleRayForwardTilted = float3::Transform(forward, float4x4::CreateFromAxisAngle(sampleRayRight, angleRot));
					float3 sampleRayForward = float3::Transform(sampleRayForwardTilted, float4x4::CreateFromAxisAngle(forward, RandomFloat(0, DirectX::XM_2PI)));
					float3 altPos = position;
					float3 altDir = sampleRayForward;
					float altDist = m_hookMaxDistance;
					float3 altIntersectPos, altIntersectNormal;
					if (raycastWorld(altPos, altDir, altDist, altIntersectPos, altIntersectNormal)) {
						if (angleRot < shortestAngle) {
							intersectionPoint = altIntersectPos;
							intersectionNormal = altIntersectNormal;
							m_hookGrabability = true;
						}
					}
				}
			}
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

			if (!m_enemy) {
				//If not an enemy, set start postitions for sending event to server
				m_startPos = position;
				m_startDir = Normalize(m_hookDest - position);
			}

			float hookAnimDuration = (m_hookDest - m_hookStart).Length() / m_hookThrowSpeed;
			m_hookAnim.setAnimation(HookAnimId::Throw, 1.f / hookAnimDuration);
		}
		else
		{
			// update hook cooldown
			decreaseHookCooldown(dt);
		}

		bool canGrab = (m_hookGrabability && m_grapplingCharges > 0);
		switch (m_hookIdleAnimState)
		{
		case GrapplingHook::HookIdleAnimState::Idle:
			if (!canGrab) {
				m_hookIdleAnimState = HookIdleAnimState::Deactivating;
				m_hookAnim.setNextAnimation(HookAnimId::Deactivate, m_hookOpenCloseAnimSpeed);
			}
			break;
		case GrapplingHook::HookIdleAnimState::Activating:
			if (!canGrab) {
				m_hookIdleAnimState = HookIdleAnimState::Deactivating;
				m_hookAnim.setNextAnimation(HookAnimId::Deactivate, m_hookOpenCloseAnimSpeed);
			}
			else if (m_hookAnim.getCurrentAnimationId() == HookAnimId::Activate && !m_hookAnim.isOngoing()) {
				m_hookIdleAnimState = HookIdleAnimState::Idle;
				m_hookAnim.setAnimation(HookAnimId::Idle, 1.0f);
			}
			break;
		case GrapplingHook::HookIdleAnimState::Deactivating:
			if (canGrab) {
				m_hookIdleAnimState = HookIdleAnimState::Activating;
				m_hookAnim.setNextAnimation(HookAnimId::Activate, m_hookOpenCloseAnimSpeed);
			}
			break;
		default:
			break;
		}

		// transform to player view
		m_hookTransform.setPosition(ropeStart);
		m_hookTransform.lookTo(forward);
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

					m_hookHitSound.setPosition(m_hookTransform.getPosition());
					m_hookHitSound.play();
					m_hookFly.stop();

					// use charge 
					if (!m_infinitePowerupActive) {
						if (m_grapplingCharges == m_grapplingMaxCharges)
							m_hookCooldown = m_hookMaxCooldown; // Start cooldown when first charge is depleted. Will keep ticking until charges are full.
						m_grapplingCharges--; // reduce hook charge
					}
				}
				else
				{
					retractHook();
				}
			}

			// transform to fit animation
			float3 hookEnd = Lerp<float3>(m_hookStart, m_hookDest, m_hookFactor); // interpolate position by animation factor (go to target destination)
			m_hookTransform.setPosition(hookEnd);
			m_rope.setPoints(ropeStart, hookEnd);
			// animate rotation
			float rotAnimThreshold = 0.75f;
			if (m_hookFactor <= rotAnimThreshold)
				m_hookTransform.lookTo(m_hookForward);
			else
			{
				float3 direction = Lerp<float3>(m_hookForward, m_hookGrabNormal, (m_hookFactor - rotAnimThreshold) / (1 - rotAnimThreshold));
				m_hookTransform.lookTo(direction);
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
			if (m_controller != nullptr) {
				//Pitch sound for reeling in the hook
				float pitch = Map(m_controller->getVelocity().Length() / m_hookMaxVelocity, 0.0f, 1.0f, 0.5f, 1.0f);
				m_reelInSound.setPitch(pitch);
				m_reelInSound.setPosition(position + forward * 0.1f);

				// throw player
				if (m_applyForce)
				{
					float3 hookDesiredVelocity = m_hookDest - position;
					float hookLength = hookDesiredVelocity.Length();
					hookDesiredVelocity.Normalize();
					hookDesiredVelocity *= m_hookMaxVelocity;
					float3 playerVelocity = m_controller->getVelocity();
					float3 velDiff = hookDesiredVelocity - playerVelocity;
					float falloff = m_hookForceFalloffDistance;
					if (hookLength > m_hookRopeMinLength + falloff)
						m_controller->addForce(velDiff * (float)(1 - pow(m_pullAcceleration, dt))); // full force
					else if (hookLength > m_hookRopeMinLength)
						m_controller->addForce(((hookLength - m_hookRopeMinLength) / falloff) * velDiff * (1 - (float)pow(m_pullAcceleration, dt))); // smooth force
				}
			}

			// transform to fit grabbed location
			m_hookTransform.setPosition(m_hookDest);
			m_hookTransform.lookTo(m_hookGrabNormal);
			m_rope.setPoints(ropeStart, m_hookDest);

			if (!m_enemy)
				GP::getInstance()->startGrappleVibration();

			// update hook cooldown
			decreaseHookCooldown(dt);
		}
		break;
	}
	case HookState::Hook_Retract:
	{
		m_reelInSound.stop();
		m_hookFly.setPosition(this->getPosition());
		m_hookFactor = Clamp<float>(m_hookFactor + (m_hookRetractSpeed / hookDistance) * (float)dt, 0, 1); // update animation
		if (m_hookFactor == 0)
		{
			m_hookFly.stop();

			m_hookState = HookState::Hook_Inactive;
			m_hookIdleAnimState = HookIdleAnimState::Deactivating;
		}

		// transform to fit animation
		float3 hookEnd = Lerp<float3>(ropeStart, m_hookDest, m_hookFactor); // interpolate position by animation factor (return to base position)
		m_hookTransform.setPosition(hookEnd);
		m_hookTransform.lookTo(m_hookDest - ropeStart);
		m_rope.setPoints(ropeStart, hookEnd);

		if (!m_enemy)
			GP::getInstance()->stopGrappleVibration();

		break;
	}
	}

	if (!m_enemy)
	{
		if (m_hookState != HookState::Hook_Inactive)
		{
			//Network::getInstance()->startGrapple(true, m_startPos, m_startDir);
		}
		else
		{
			//Network::getInstance()->stopGrapple(true);
		}
	}

	m_hookAnim.setPosition(m_hookTransform.getPosition());
	m_hookAnim.setRotation(m_hookTransform.getRotation());
	m_hookAnim.setScale(m_hookTransform.getScale());
	bool shouldLoop = (m_hookState == HookState::Hook_Inactive && m_hookIdleAnimState == HookIdleAnimState::Idle);
	m_hookAnim.setLooping(shouldLoop);
	m_hookAnim.update(dt);
}

void GrapplingHook::reset()
{
	m_hookFactor = 0;
	m_hookCooldown = 0;
	m_grapplingCharges = m_grapplingMaxCharges;
	m_hookState = Hook_Inactive;
	m_previousActivation = false;
	m_activated = false;
	m_ignoreActivation = false;
}

void GrapplingHook::usePullForce(bool state)
{
	m_applyForce = state;
}

void GrapplingHook::setEnemy(bool state)
{
	m_enemy = state;
	if (state)
	{
		m_hookLocalBasePosition = float3(0, 0, 0);
	}
	usePullForce(!state);
}

void GrapplingHook::setStartData(float3 pos, float3 dir)
{
	m_startPos = pos;
	m_startDir = dir;
}

GrapplingHook::GrapplingHook(CharacterController* controller)
{
	m_controller = controller;

	m_hookTransform.setScale(m_hookBaseScale);

	m_hookAnim.load(m_grapplingHookFbx_default);

	m_hookShootSound.setSound("hookShoot");
	m_hookHitSound.setSound("hookHit");
	m_hookRelease.setSound("hookRelease");
	m_hookFly.setSound("hookFly");
	m_reelInSound.setSound("grapple_reel");
	m_reelInSound.setSoundAttenuation(exponentialAttenuation, 0.65f, 0.0f);
	m_reelInSound.setCulling(false);

	setEnemy(false);
}

void GrapplingHook::setChangesToMax()
{
	m_grapplingCharges = m_grapplingMaxCharges;
}

void GrapplingHook::setInfiniteRange(bool active)
{
	int animId = m_hookAnim.getCurrentAnimationId();
	float animSpeed = m_hookAnim.getAnimationSpeed();
	float animTime = m_hookAnim.getAnimationTime();
	if (active)
	{
		m_hookMaxDistance = 100.f;
		m_hookThrowSpeed = m_hookBaseThrowSpeed * 5;
		m_hookRetractSpeed = m_hookBaseRetractSpeed * 5;
		m_hookAnim.load(m_grapplingHookFbx_gold); // TODO replace with gold
	}
	else
	{
		m_hookMaxDistance = m_hookBaseMaxDistance;
		m_hookThrowSpeed = m_hookBaseThrowSpeed;
		m_hookRetractSpeed = m_hookBaseRetractSpeed;
		m_hookAnim.load(m_grapplingHookFbx_default);
	}
	m_hookAnim.setAnimation(animId, animSpeed);
	m_hookAnim.setAnimationTime(animTime);

	m_infinitePowerupActive = active;
}


GrapplingHook::~GrapplingHook()
{
}