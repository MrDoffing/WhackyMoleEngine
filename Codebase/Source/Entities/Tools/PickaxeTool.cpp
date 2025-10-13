#include "pch.h"
#include "PickaxeTool.h"
#include "Scene.h"
#include "Controls.h"
#include "UIEvents.h"
#include "BoomerangPickaxe.h"
#include "Localization.h"

void PickaxeTool::_draw(const float4x4& matrix)
{
	bool isThrowing = (m_state == State::Throwing_Active);
	if (!isThrowing) {
		//m_animation.draw(matrix);
	}

	if (!isThrowing) {
		float4x4 toolMatrix = getDrawTransform(getScene()->getPlayer().getAnimatedCharacter());
		Graphics::getInstance()->debugDraw_model("Pickaxe.fbx", toolMatrix, float3::One);
	}
}

float4x4 PickaxeTool::getDrawTransform(DrawableAnimation& player)
{
	float4x4 boneMatrix = player.getBoneMatrix(49);
	float4x4 toolMatrix = float4x4::CreateRotationX(DirectX::XM_PI / 2) * boneMatrix;
	return toolMatrix;
}

void PickaxeTool::_update(float dt)
{
	// update animation
	float preAnimationTime = m_animation.getAnimationTime();
	m_animation.update(dt);

	// Update throw cooldown
	m_throwedCooldownTimer = max(m_throwedCooldownTimer - dt, 0.f);

	// update state
	switch (m_state)
	{
	case State::Idle: {
		if (m_digActionPressed) {
			setState(State::Digging);
			getScene()->getPlayer().triggerDigAnim(PlayerStateMachine::Animation::Pickaxe_Mining, 1.f / (25.f / 60));
		}
		else if (!m_animation.isOngoing()) {
			setAnimation(getAnimationIdFromState(m_state));
			//getScene()->getPlayer().triggerDigAnim(PlayerStateMachine::Animation::Pickaxe_Holding, 1.f / (25.f / 60), RightArmAnimMode::Looping);
		}
		break;
	}
	case State::Digging: {
		// update strike state
		if (preAnimationTime < m_hitThresholdForAnimation && m_animation.getAnimationTime() >= m_hitThresholdForAnimation) {
			// hit world
			hitWorld();
		}
		if (!m_animation.isOngoing()) {
			if (m_digActionPressed) {
				setAnimation(getAnimationIdFromState(m_state));
				getScene()->getPlayer().triggerDigAnim(PlayerStateMachine::Animation::Pickaxe_Mining, 1.f / (25.f / 60));
			}
			else {
				setState(State::Idle);
			}
		}
		break;
	}
	case State::Throwing_Begin: {
		setState(State::Throwing_Active);
		// spawn boomerang
		std::shared_ptr<GameObject> gobj = getScene()->createNetworkGameObject(Scene::NOT_BoomerangPickaxe);
		BoomerangPickaxe* obj = static_cast<BoomerangPickaxe*>(gobj.get());
		float3 dir = float3::Transform(float3(0, 0, 1), float4x4::CreateFromQuaternion(getRotation()));
		float3 color = (getScene() ? getScene()->getPlayer().getPlayerState()->getData().teamColor : float3::One);
		obj->init(getPosition(), dir, color, Network::getInstance()->getClientId());
		m_throwedPickaxe = obj->getID();

		getScene()->getPlayer().triggerDigAnim(PlayerStateMachine::Animation::Pickaxe_Mining, 2.f, RightArmAnimMode::Single);
		break;
	}
	case State::Throwing_Active: {
		if (m_throwedPickaxe != INSTANCE_ID_NULL) {
			std::shared_ptr<GameObject> obj = getScene()->getGameObject(m_throwedPickaxe);
			if (obj.get() == nullptr) {
				m_throwedPickaxe = INSTANCE_ID_NULL;
			}
		}
		if (m_throwedPickaxe == INSTANCE_ID_NULL) {
			setState(State::Idle);
		}
		break;
	}
	}
}

PickaxeTool::AnimationId PickaxeTool::getAnimationIdFromState(State state) const
{
	switch (state)
	{
	case State::Idle:
		return AnimationId::Idle;
		break;
	case State::Digging:
		return (AnimationId)RandomInt((int)AnimationId::Dig1, (int)AnimationId::Dig3);
		break;
	case State::Throwing_Begin:
		return AnimationId::Throw;
	case State::Throwing_Active:
		return AnimationId::Idle;
		break;
	}
	return AnimationId::Idle;
}

void PickaxeTool::setAnimation(AnimationId id)
{
	m_animId = id;
	m_animation.setAnimation((int)id, getStats().speed);
}

void PickaxeTool::setState(State state)
{
	m_state = state;
	setAnimation(getAnimationIdFromState(state));
}

void PickaxeTool::onEquipped()
{

}

void PickaxeTool::onUnequipped()
{
	m_digActionPressed = false;
	// Note: To remove exploitation of reseting throw cooldown, tool isnt reset for specific cases.
	bool isThrowingState = (m_state == State::Throwing_Active);
	if (!isThrowingState)
		setState(State::Idle);
}

bool PickaxeTool::isActive() const
{
	return m_state != State::Idle;
}

void PickaxeTool::updateInteraction(float dt)
{
	if (m_state == State::Idle || m_state == State::Digging) {
		m_digActionPressed = (Controls::controlDown(Controls::PRIMARY) && IO::get()->getMouseMode() == DirectX::Mouse::MODE_RELATIVE);
		const bool isReadyToThrow = m_throwedCooldownTimer <= 0.f;
		if (Controls::controlDown(Controls::PRIMARY_SPECIAL) && isReadyToThrow) {
			setState(State::Throwing_Begin);
			m_throwedCooldownTimer = THROWED_PICKAXE_COOLDOWN;
		}
	}
}

void PickaxeTool::reset()
{
}

void PickaxeTool::onInitilization()
{
	MeleeTool::onInitilization();

	m_animation.load("PickaxeAnimated2.fbx");
	m_animation.setAnimation(0);
	m_animation.setRenderingSpace(
		DrawableAnimation::RenderingSpace::WorldSpace |
		DrawableAnimation::RenderingSpace::ViewSpace);

	// update loadout quick view with info
	SupplyLoadoutQuickViewEvent event;
	event.toolType = SupplyLoadoutQuickViewEvent::MeleeTool;
	event.toolName = Localization::getWString(L"ui.tools.pickaxe");
	event.controlsInfo.push_back(SupplyLoadoutQuickViewEvent::ControlSetupInfo {
		L"pickaxe.svg",
			Localization::getWString(L"ui.tools.controls.pickaxe.swing"),
			(int)Controls::ControlFunction::PRIMARY,
			Localization::getWString(L"ui.tools.controls.pickaxe.swing_desc")
	});
	event.controlsInfo.push_back(SupplyLoadoutQuickViewEvent::ControlSetupInfo {
		L"pickaxe.svg",
			Localization::getWString(L"ui.tools.controls.pickaxe.throw"),
			(int)Controls::ControlFunction::PRIMARY_SPECIAL,
			Localization::getWString(L"ui.tools.controls.pickaxe.throw_desc")
	});
	event.dispatch();
}

PickaxeTool::PickaxeTool()
	: MeleeTool(MeleeToolType::Pickaxe)
{
	MeleeToolSettings toolSettings;
	toolSettings.sweepHitSphereRadius = 0.2f; // sweep sphere radius
	toolSettings.sweepOffset = 0.05f; // sweep offset from origin position
	toolSettings.sweepRange = 0.6f; // sweep distance
	toolSettings.damage = 30.f; // damage per hit
	toolSettings.hitRange = 0.84f; // max raycast distance (used when raycasting against bugs)
	toolSettings.speed = 1.f; // animation speed
	toolSettings.digRadius = 0.4f; // terrain destruction radius
	toolSettings.knockbackStrength = 2.f;
	MeleeTool::setStats(toolSettings);
}

