#include "pch.h"
#include "ShovelTool.h"
#include "Scene.h"
#include "Controls.h"
#include "ECS_Components.h"

void ShovelTool::_draw(const float4x4& matrix)
{
	//m_animation.draw(matrix);

	static float3 toolOffset(0,0,-0.24f);
	//if (ImGui::Begin("Tool Mole Placement")) {
	//	ImGui::DragFloat3("Offset", &toolOffset.x, 0.01f);
	//}
	//ImGui::End();

	float4x4 boneMatrix = getScene()->getPlayer().getAnimatedCharacter().getBoneMatrix(32);
	float4x4 toolMatrix = float4x4::CreateScale(0.02f) * float4x4::CreateTranslation(toolOffset) * float4x4::CreateRotationX(DirectX::XM_PI) * boneMatrix;
	Graphics::getInstance()->debugDraw_model("shovel.fbx", toolMatrix, float3::One);
}

void ShovelTool::_update(double dt)
{
	bool canReachTerrain = this->canReachTerrain();

	// update state
	switch (m_state)
	{
	case State::Idle:
		if (m_digActionPressed) {
			setState(State::Digging);
			setAnimation(canReachTerrain ? AnimationId::Dig : AnimationId::Hit);
			getScene()->getPlayer().triggerDigAnim(1.f / (50.f / 60));
		}
		else if (m_reflectActionPressed) {
			setState(State::Reflecting);
			setAnimation(AnimationId::Hit);
			getScene()->getPlayer().triggerDigAnim(1.f / (50.f / 60));
		}
		else if (!m_animation.isOngoing()) {
			setAnimation(AnimationId::Idle);
		}
		break;
	case State::Digging:
		if (!m_animation.isOngoing()) {
			if (m_digActionPressed) {
				setAnimation(canReachTerrain ? AnimationId::Dig : AnimationId::Hit);
				getScene()->getPlayer().triggerDigAnim(1.f / (50.f / 60));
			}
			else {
				setState(State::Idle);
				setAnimation(AnimationId::Idle);
			}
		}
		break;
	case State::Reflecting:
		if (!m_animation.isOngoing()) {
			if (m_reflectActionPressed) {
				setAnimation(AnimationId::Hit);
				getScene()->getPlayer().triggerDigAnim(1.f / (50.f / 60));
			}
			else {
				setState(State::Idle);
				setAnimation(AnimationId::Idle);
			}
		}
		break;
	}

	// update animation
	float preAnimationTime = m_animation.getAnimationTime();
	m_animation.setAnimationSpeed(getStats().speed);
	m_animation.update(dt);

	// update strike state
	if (m_state == State::Digging && preAnimationTime < m_hitThresholdForAnimation && m_animation.getAnimationTime() >= m_hitThresholdForAnimation) {
		// hit world
		bool anyHits = hitWorld();
		// handle hit and miss animation switching
		if (m_animation.getCurrentAnimationId() == (int)AnimationId::Hit) {

			if (anyHits)
			{
				//m_sound_hit.play();
			}
			else
			{
				// switch to miss animation
				float animTime = m_animation.getAnimationTime();
				setAnimation(AnimationId::Miss);
				m_animation.setAnimationTime(animTime);
				m_sound_swing.play();
			}
		}
	}
	if (m_state == State::Reflecting) {
		const std::vector<ECS_Entity*>& objects = getScene()->getECSEntitiesWithComponent<TagInterface_Reflectable>();
		for (ECS_Entity* entity : objects) {
			GameObject* object = entity->getComponent<GameObject>();
			float dotProduct = getForward().Dot(object->getPosition() - getPosition());
			float distance = (object->getPosition() - getPosition()).Length();
			if (distance < 1.f && dotProduct > 0.f) {
				TagInterface_Reflectable* objInterface = entity->getComponent<TagInterface_Reflectable>();
				objInterface->onReflect(getPosition(), getScene()->getPlayer().getClientId());
			}
		}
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

void ShovelTool::setAnimation(AnimationId id)
{
	m_animId = id;
	m_animation.setAnimation((int)id, 1.f);
}

void ShovelTool::setState(State state)
{
	m_state = state;
}

void ShovelTool::onUnequipped()
{
	setState(State::Idle);
	setAnimation(AnimationId::Idle);
	m_digActionPressed = false;
	m_reflectActionPressed = false;
}

bool ShovelTool::isActive() const
{
	return m_state != State::Idle;
}

void ShovelTool::updateInteraction(double dt)
{
	m_digActionPressed = (Controls::controlDown(Controls::PRIMARY) && IO::get()->getMouseMode() == DirectX::Mouse::MODE_RELATIVE);
	m_reflectActionPressed = (Controls::controlDown(Controls::SECONDARY) && IO::get()->getMouseMode() == DirectX::Mouse::MODE_RELATIVE);
}

void ShovelTool::reset()
{
}

void ShovelTool::onInitilization()
{
	MeleeTool::onInitilization();

	m_animation.load("shovel.fbx");
	m_animation.setAnimation(0);
	m_animation.setRenderingSpace(
		DrawableAnimation::RenderingSpace::WorldSpace |
		DrawableAnimation::RenderingSpace::ViewSpace);
	m_animation.setScale(0.02f);

	m_sound_swing.setSound("pickaxeSwing");
	m_sound_hit.setSound("shovelHit");

	// update loadout quick view with info
	SupplyLoadoutQuickViewEvent event;
	event.toolType = SupplyLoadoutQuickViewEvent::MeleeTool;
	event.toolName = L"Shovel Tool";
	event.controlsInfo.push_back(SupplyLoadoutQuickViewEvent::ControlSetupInfo {
		L"pickaxe.svg",
			L"Swing",
			(int)Controls::ControlFunction::PRIMARY,
			L"Close-range melee weapon."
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
	toolSettings.hitRange = 0.84f; // max raycast distance (used when raycasting against bugs)
	toolSettings.speed = 1.f; // animation speed
	toolSettings.digRadius = 0.6f; // terrain destruction radius
	toolSettings.knockbackStrength = 4.f;
	MeleeTool::setStats(toolSettings);
}
