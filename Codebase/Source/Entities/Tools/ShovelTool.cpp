#include "pch.h"
#include "ShovelTool.h"
#include "Scene.h"
#include "Controls.h"
#include "Localization.h"

void ShovelTool::_draw(const float4x4& matrix)
{
	float4x4 toolMatrix = getDrawTransform(getScene()->getPlayer().getAnimatedCharacter());
	Graphics::getInstance()->debugDraw_model("shovel.fbx", toolMatrix, float3::One);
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

	if (ImGui::Begin("Testing Window")) {
		ImGui::SliderFloat("Hit Threshold", &m_hitAnim_hitThreshold, 0, 1.f);
	}
	ImGui::End();

	// update animation
	float preAnimationTime = m_hitAnim_timer;
	m_hitAnim_timer = Clamp<float>(m_hitAnim_timer + dt * m_hitAnim_speed, 0, m_hitAnim_fullDuration);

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
	m_digActionPressed = (Controls::controlDown(Controls::PRIMARY) && IO::get()->getMouseMode() == DirectX::Mouse::MODE_RELATIVE);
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
