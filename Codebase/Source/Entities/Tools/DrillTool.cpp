#include "pch.h"
#include "DrillTool.h"
#include "Scene.h"
#include "Controls.h"
#include "Localization.h"

void DrillTool::_draw(const float4x4& matrix)
{
	//m_animation.draw(matrix);

	// DEBUG drill placement
	//static float3 toolOffset = float3(0.f, 0.21f, -0.01f);
	//static float rotX = -1.66f;
	//if (ImGui::Begin("Drill Tool")) {
	//	ImGui::DragFloat3("Offset", &toolOffset.x, 0.01f);
	//	ImGui::DragFloat("RotX", &rotX, 0.01f);
	//}
	//ImGui::End();
	auto toolMatrix = getDrawTransform(getScene()->getPlayer().getAnimatedCharacter());
	Graphics::getInstance()->debugDraw_model("drill.fbx", toolMatrix, float3::One);
}

float4x4 DrillTool::getDrawTransform(DrawableAnimation& player)
{
	const float3 toolOffset = float3(0.f, 0.21f, -0.01f);
	const float rotX = -1.66f;
	float4x4 boneMatrix = player.getBoneMatrix(32);
	float4x4 toolMatrix = float4x4::CreateScale(0.02f) * float4x4::CreateRotationX(rotX) * float4x4::CreateTranslation(toolOffset) * boneMatrix;

	return toolMatrix;
}

void DrillTool::_update(double dt)
{
	bool canReach = this->hitWorld(true); // check if hit

	float3 localShake = float3::Zero;

	// Update sound positions
	m_drillActive.setPosition(m_linkedScene->getPlayer().getPosition());
	m_drillWindUp.setPosition(m_linkedScene->getPlayer().getPosition());
	m_drillWindDown.setPosition(m_linkedScene->getPlayer().getPosition());

	// update state
	switch (m_state)
	{
	case State::Idle:

		if (m_digActionPressed) {
			setState(State::DrillBegin);
			setAnimation(AnimationId::DigBegin);
			//m_drillIdle.stop();
			m_drillWindUp.play();
		}
		else if (!m_animation.isOngoing()) {
			setAnimation(AnimationId::Idle);
		}
		break;
	case State::DrillBegin:

		if (!m_animation.isOngoing()) { // if animation done

			setState(State::Digging);
			m_drillWindDown.stop();
			m_drillActive.play();
			getScene()->getPlayer().triggerDigAnim(NetShared::AnimationEvent::Pose, 1.f, RightArmAnimMode::Freeze);
		}
		break;
	case State::DrillEnd:

		if (!m_animation.isOngoing()) { // if animation done
			setState(State::Idle);
			setAnimation(AnimationId::Idle);
			//m_drillIdle.play();
			getScene()->getPlayer().resetDigAnim();
		}
		break;
	case State::Digging:
		if (m_digActionPressed) {

			// destruction logic
			m_drillTimer += (float)dt;
			if (m_drillTimer > m_drillDestructionDuration) {
				m_drillTimer -= m_drillDestructionDuration;
				bool hit = hitWorld();
			}
			// shake
			const float shakeIntensity = (canReach ? 0.0025f : 0.0005f);
			const float shakeSpeed = 100.f;
			m_shakeTimer += (float)dt;
			localShake.x = cos(m_shakeTimer * shakeSpeed) * shakeIntensity;
			localShake.y = sin(m_shakeTimer * shakeSpeed) * shakeIntensity;
		}
		else {
			m_drillTimer = 0.f; // reset
			m_shakeTimer = 0.f;
			setState(State::DrillEnd);
			setAnimation(AnimationId::DigEnd);

			m_drillActive.stop();
			m_drillWindUp.stop();
			m_drillWindDown.play();
		}
		break;
	}


	// update animation
	float preAnimationTime = m_animation.getAnimationTime();
	m_animation.setAnimationSpeed(getStats().speed);
	m_animation.update(dt);
	float3 worldShake = float3::Transform(localShake, getRotationMatrix());
	m_animation.setPosition(worldShake);


	//// update strike state
	//if (m_state == State::Digging && preAnimationTime < m_hitThresholdForAnimation && m_animation.getAnimationTime() >= m_hitThresholdForAnimation) {
	//	// hit world
	//	bool anyHits = hitWorld();
	//	// handle hit and miss animation switching
	//	if (m_animation.getCurrentAnimationId() == (int)AnimationId::Hit && !anyHits) {
	//		// switch to miss animation
	//		float animTime = m_animation.getAnimationTime();
	//		setAnimation(AnimationId::Miss);
	//		m_animation.setAnimationTime(animTime);
	//	}
	//}
}

void DrillTool::setAnimation(AnimationId id)
{
	m_animId = id;
	m_animation.setAnimation((int)id, 1.f);
}

void DrillTool::setState(State state)
{
	m_state = state;
}

void DrillTool::onEquipped()
{
}

void DrillTool::onUnequipped()
{
	m_digActionPressed = false;
	setState(State::Idle);
	setAnimation(AnimationId::Idle);
	m_drillTimer = 0.f;
	m_shakeTimer = 0.f;

	m_drillActive.stop();
	m_drillWindUp.stop();
	m_drillWindDown.stop();

	getScene()->getPlayer().resetDigAnim();
}

bool DrillTool::isActive() const
{
	return m_state != State::Idle;
}

void DrillTool::updateInteraction(double dt)
{
	m_digActionPressed = (Controls::controlDown(Controls::PRIMARY) && IO::get()->getMouseMode() == DirectX::Mouse::MODE_RELATIVE);
}

void DrillTool::reset()
{
}

void DrillTool::onInitilization()
{
	MeleeTool::onInitilization();

	m_drillActive.setSound("drillActive");
	m_drillWindUp.setSound("drillWindUp");
	m_drillWindDown.setSound("drillWindDown");

	m_animation.load("drill.fbx");
	m_animation.setAnimation(0);
	m_animation.setRenderingSpace(
		DrawableAnimation::RenderingSpace::WorldSpace |
		DrawableAnimation::RenderingSpace::ViewSpace);
	m_animation.setScale(0.02f);

	// update loadout quick view with info
	SupplyLoadoutQuickViewEvent event;
	event.toolType = SupplyLoadoutQuickViewEvent::MeleeTool;
	event.toolName = Localization::getWString(L"ui.tools.drill");
	event.controlsInfo.push_back(SupplyLoadoutQuickViewEvent::ControlSetupInfo {
		L"pickaxe.svg",
			Localization::getWString(L"ui.tools.controls.drill.excavate"),
			(int)Controls::ControlFunction::PRIMARY,
			Localization::getWString(L"ui.tools.controls.drill.excavate_desc")
	});
	event.dispatch();
}

DrillTool::DrillTool()
	: MeleeTool(MeleeToolType::Drill)
{
	MeleeToolSettings toolSettings;
	toolSettings.sweepHitSphereRadius = 0.2f; // sweep sphere radius
	toolSettings.sweepOffset = 0.05f; // sweep offset from origin position
	toolSettings.sweepRange = 0.6f; // sweep distance
	toolSettings.damage = 10.f; // damage per hit
	toolSettings.hitRange = 0.84f; // max raycast distance (used when raycasting against bugs)
	toolSettings.speed = 1.f; // animation speed
	toolSettings.digRadius = 0.4f; // terrain destruction radius
	toolSettings.knockbackStrength = 1.f;
	MeleeTool::setStats(toolSettings);
}
