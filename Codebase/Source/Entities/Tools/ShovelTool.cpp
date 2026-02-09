#include "pch.h"
#include "ShovelTool.h"
#include "ShovelHook.h"
#include "Scene.h"
#include "Controls.h"
#include "Localization.h"

void ShovelTool::_draw(const float4x4& matrix)
{
	float4x4 toolMatrix = getDrawTransform(getScene()->getPlayer().getAnimatedCharacter());
	Graphics::getInstance()->debugDraw_model("shovel.fbx", toolMatrix, float3::One);

	if (m_state == State::Throwing_Charge) {
		const float timeSpan = 1.f; // in seconds
		const int linesPerSec = 50;
		const int lineCount = int(timeSpan * linesPerSec);
		const float timeStep = 1.f / linesPerSec;
		const float3 dir = float3::Transform(float3(0, 0, 1), float4x4::CreateFromQuaternion(getRotation()));
		const float throwForce = Lerp<float>(m_throwForce_min, m_throwForce_max, m_throwCharge / m_throwChargeDuration);
		float3 velocity = dir * throwForce;
		float3 linePos = getPosition();
		for (size_t i = 0; i < lineCount; i++)
		{
			velocity += m_shovelHookGravity * float3(0, -1, 0) * timeStep;
			float3 nextLinePos = linePos + velocity * timeStep;
			Graphics::getInstance()->debugDraw_line(linePos, nextLinePos, float3::One);
			linePos = nextLinePos;
		}
	}
}

float4x4 ShovelTool::getDrawTransform(DrawableAnimation& player)
{
	static float3 toolOffset(0, 0, -0.24f);

	float4x4 boneMatrix = player.getBoneMatrix(49);
	float4x4 toolMatrix = float4x4::CreateRotationX(DirectX::XM_PI / 2) * boneMatrix;
	//float4x4 toolMatrix = float4x4::CreateScale(0.02f) * float4x4::CreateTranslation(toolOffset) * float4x4::CreateRotationX(DirectX::XM_PI) * boneMatrix;

	return toolMatrix;
}

void ShovelTool::_update(float dt)
{
	bool canReachTerrain = this->canReachTerrain();

	// update animation
	float preAnimationTime = m_hitAnim_timer;
	m_hitAnim_timer = Clamp<float>(m_hitAnim_timer + dt * m_hitAnim_speed, 0, m_hitAnim_fullDuration);

	// Update throw cooldown
	m_throwedCooldownTimer = max(m_throwedCooldownTimer - dt, 0.f);

	// update state
	switch (m_state)
	{
	case State::Idle:
		if (m_digActionPressed) {
			setState(State::Digging);
			const PlayerStateMachine::Animation::Enum playerAnim = canReachTerrain ? PlayerStateMachine::Animation::Spade_Mining : PlayerStateMachine::Animation::Spade_Hit;
			getScene()->getPlayer().triggerDigAnim(playerAnim, m_hitAnim_speed);
			m_hitAnim_timer = 0.f; // reset
		}
		break;
	case State::Digging:
		if (m_hitAnim_timer >= m_hitAnim_fullDuration) {
			if (m_digActionPressed) {
				m_hitAnim_timer = 0.f; // reset
				const PlayerStateMachine::Animation::Enum playerAnim = canReachTerrain ? PlayerStateMachine::Animation::Spade_Mining : PlayerStateMachine::Animation::Spade_Hit;
				getScene()->getPlayer().triggerDigAnim(playerAnim, m_hitAnim_speed);
			}
			else {
				setState(State::Idle);
			}
		}
		break;
	case State::Throwing_Charge: {
		m_throwCharge = Clamp(m_throwCharge + dt, 0.f, m_throwChargeDuration);
		if (!m_specialActionPressed) {
			m_throwedCooldownTimer = THROWED_SHOVEL_COOLDOWN;
			setState(State::Throwing_Begin);
		}
		break;
	}
	case State::Throwing_Begin: {
		setState(State::Throwing_Active);
		// spawn hook
		std::shared_ptr<GameObject> gobj = getScene()->createNetworkGameObject(Scene::NOT_ShovelHook);
		ShovelHook* obj = static_cast<ShovelHook*>(gobj.get());
		float3 dir = float3::Transform(float3(0, 0, 1), float4x4::CreateFromQuaternion(getRotation()));
		float3 color = (getScene() ? getScene()->getPlayer().getPlayerState()->getData().teamColor : float3::One);
		float throwForce = Lerp<float>(m_throwForce_min, m_throwForce_max, m_throwCharge / m_throwChargeDuration);
		obj->init(getPosition(), dir * throwForce, color, Network::getInstance()->getClientId());
		m_throwedShovel = obj->getID();

		const PlayerStateMachine::Animation::Enum playerAnim = canReachTerrain ? PlayerStateMachine::Animation::Spade_Mining : PlayerStateMachine::Animation::Spade_Hit;
		getScene()->getPlayer().triggerDigAnim(playerAnim, m_hitAnim_speed, RightArmAnimMode::Single);
		break;
	}
	case State::Throwing_Active: {
		if (m_throwedShovel != INSTANCE_ID_NULL) {
			std::shared_ptr<GameObject> obj = getScene()->getGameObject(m_throwedShovel);
			if (obj.get() == nullptr) {
				m_throwedShovel = INSTANCE_ID_NULL;
			}
		}
		if (m_throwedShovel == INSTANCE_ID_NULL) {
			setState(State::Idle);
		}
		break;
	}
	}

	// update strike state
	if (m_state == State::Digging && preAnimationTime < m_hitAnim_hitThreshold && m_hitAnim_timer >= m_hitAnim_hitThreshold) {
		// hit world
		bool anyHits = hitWorld();
		// handle hit and miss animation switching
		//if (m_animation.getCurrentAnimationId() == (int)AnimationId::Hit) {

		//	if (anyHits)
		//	{
		//		//m_sound_hit.play();
		//	}
		//	else
		//	{
		//		// switch to miss animation
		//		float animTime = m_animation.getAnimationTime();
		//		setAnimation(AnimationId::Miss);
		//		m_animation.setAnimationTime(animTime);
		//		m_sound_swing.play();
		//	}
		//}
	}
}

bool ShovelTool::canReachTerrain() const
{
	const MeleeToolSettings& toolParams = getStats();
	const float maxRayDist = toolParams.hitRange;

	const float3 rayPoint = getPosition();
	const float3 rayDirection = getForward();
	float rayDistance = maxRayDist;
	float3 intersectionPoint, intersectionNormal;
	if (getScene()->m_mc->raycast(rayPoint, rayDirection, rayDistance, intersectionPoint, intersectionNormal))
	{
		return true;
	}
	return false;
}

void ShovelTool::setState(State state)
{
	m_state = state;
}

void ShovelTool::onUnequipped()
{
	setState(State::Idle);
	m_digActionPressed = false;
}

bool ShovelTool::isActive() const
{
	return m_state != State::Idle;
}

void ShovelTool::updateInteraction(float dt)
{
	if (IO::get()->getMouseMode() == DirectX::Mouse::MODE_RELATIVE) {
		m_specialActionPressed = Controls::controlDown(Controls::PRIMARY_SPECIAL);
		m_digActionPressed = Controls::controlDown(Controls::PRIMARY);
		if (m_state == State::Idle || m_state == State::Digging) {
			const bool isReadyToThrow = m_throwedCooldownTimer <= 0.f;
			if (m_specialActionPressed && isReadyToThrow) {
				setState(State::Throwing_Charge);
				m_throwCharge = 0.f;
			}
		}
	}
}

void ShovelTool::reset()
{
}

void ShovelTool::onInitilization()
{
	MeleeTool::onInitilization();

	m_sound_swing.setSound("pickaxeSwing");
	m_sound_hit.setSound("shovelHit");

	// update loadout quick view with info
	SupplyLoadoutQuickViewEvent event;
	event.toolType = SupplyLoadoutQuickViewEvent::MeleeTool;
	event.toolName = Localization::getWString(L"ui.tools.shovel");
	event.controlsInfo.push_back(SupplyLoadoutQuickViewEvent::ControlSetupInfo{
		L"shovel.svg",
			Localization::getWString(L"ui.tools.controls.shovel.dig"),
			(int)Controls::ControlFunction::PRIMARY,
			Localization::getWString(L"ui.tools.controls.shovel.dig_desc")
		});
	event.controlsInfo.push_back(SupplyLoadoutQuickViewEvent::ControlSetupInfo{
	L"shovelThrow.svg",
		Localization::getWString(L"ui.tools.controls.shovel.throw"),
		(int)Controls::ControlFunction::PRIMARY_SPECIAL,
		Localization::getWString(L"ui.tools.controls.shovel.throw_desc")
		});
	event.dispatch();
}

ShovelTool::ShovelTool()
	: MeleeTool(MeleeToolType::Shovel)
{
	MeleeToolSettings toolSettings;
	toolSettings.sweepHitSphereRadius = 0.2f; // sweep sphere radius
	toolSettings.sweepOffset = 0.05f; // sweep offset from origin position
	toolSettings.sweepRange = 0.6f; // sweep distance
	toolSettings.damage = 60.f; // damage per hit
	toolSettings.mineralDamage = 22.f; // damage per hit
	toolSettings.hitRange = 0.84f; // max raycast distance (used when raycasting against bugs)
	toolSettings.digRadius = 0.6f; // terrain destruction radius
	toolSettings.knockbackStrength = 4.f;
	MeleeTool::setStats(toolSettings);
}
