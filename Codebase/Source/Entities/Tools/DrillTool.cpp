#include "pch.h"
#include "DrillTool.h"
#include "Scene.h"
#include "Controls.h"
#include "Localization.h"

void DrillTool::_draw(const float4x4& matrix)
{
	// Draw drill tool
	const bool canReach = this->hitWorld(true); // check if hit
	const float shakeIntensity = (canReach ? 0.3f : 0.1f);
	const float shakeSpeed = 100.f;
	const float3 localShake = float3(
		cos(m_shakeTimer * shakeSpeed) * shakeIntensity,
		sin(m_shakeTimer * shakeSpeed) * shakeIntensity,
		0.f);
	const float4x4 shakeTranslationMatrix = float4x4::CreateTranslation(localShake);

	float4x4 toolMatrix = getDrawTransform(getScene()->getPlayer().getAnimatedCharacter());
	toolMatrix = shakeTranslationMatrix * toolMatrix; // apply shake
	Graphics::getInstance()->debugDraw_model("drill.fbx", toolMatrix, float3::One);
}

float4x4 DrillTool::getDrawTransform(DrawableAnimation& player)
{
	const float3 toolOffset = float3(0.f, 0.21f, -0.01f);
	const float rotX = -1.66f;
	float4x4 boneMatrix = player.getBoneMatrix(49);
	float4x4 toolMatrix = float4x4::CreateScale(0.02f) * float4x4::CreateRotationX(rotX) * float4x4::CreateTranslation(toolOffset) * boneMatrix;

	return toolMatrix;
}

void DrillTool::_update(float dt)
{
	
	{ // Update spring glove
		DrawableAnimation& anim = getScene()->getPlayer().getAnimatedCharacter();
		float3 bonePos = anim.getBonePosition(49);
		float3 forward = anim.getForward();
		float3 right = anim.getRight();
		float3 up = anim.getUp();
		float3 offset = forward * 0.1f + up * -0.1f + right * -0.02f;

		const Camera& camera = Graphics::getInstance()->getActiveCamera();
		float3 desiredToolTarget = camera.getPosition() + camera.getForward() * 2.f;
		m_springGlove->setPosition(bonePos + offset);
		m_springGlove->lookAt(desiredToolTarget);
		m_springGlove->update(dt);
	}

	// Update sound positions
	m_drillActive.setPosition(m_linkedScene->getPlayer().getPosition());
	m_drillWindUp.setPosition(m_linkedScene->getPlayer().getPosition());
	m_drillWindDown.setPosition(m_linkedScene->getPlayer().getPosition());

	// Update drill timer
	m_drillTimer += dt;

	// update state
	switch (m_state)
	{
	case State::Idle:
		if (m_digActionPressed) {
			m_drillTimer = 0.f;
			setState(State::DrillBegin);
			//m_drillIdle.stop();
			m_drillWindUp.play();
		}
		else if (m_specialActionPressed) {
			m_springGlove->punch();
			getScene()->getPlayer().triggerDigAnim(PlayerStateMachine::Animation::T_Pose, 1.f, RightArmAnimMode::Freeze);
			setState(State::DrillSpecialActive);
			m_springGlove->setVisibility(true);
		}
		break;
	case State::DrillBegin:
		if (m_drillTimer >= m_drillAnim_beginDuration) { // if animation done
			m_drillTimer -= m_drillAnim_beginDuration;
			setState(State::Digging);
			m_drillWindDown.stop();
			m_drillActive.play();
			getScene()->getPlayer().triggerDigAnim(PlayerStateMachine::Animation::T_Pose, 1.f, RightArmAnimMode::Freeze);
		}
		break;
	case State::DrillEnd:
		if (m_drillTimer >= m_drillAnim_endDuration) { // if animation done
			m_drillTimer -= m_drillAnim_endDuration;
			setState(State::Idle);
			//m_drillIdle.play();
			getScene()->getPlayer().resetDigAnim();
		}
		break;
	case State::Digging:
		if (m_digActionPressed) {

			// destruction logic
			const float drillCycleDuration = 1.f / m_drillAnim_hitsPerSecond;
			if (m_drillTimer >= drillCycleDuration) {
				m_drillTimer -= drillCycleDuration;
				bool hit = hitWorld();
			}
			// shake
			m_shakeTimer += dt;
		}
		else {
			m_drillTimer = 0.f; // reset
			m_shakeTimer = 0.f;
			setState(State::DrillEnd);

			m_drillActive.stop();
			m_drillWindUp.stop();
			m_drillWindDown.play();
		}
		break;
	case State::DrillSpecialActive:
		if (m_springGlove->isIdle())
		{
			setState(State::Idle);
			m_springGlove->setVisibility(false);
		}
		break;
	
	}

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
	m_specialActionPressed = false;
	m_springGlove->setVisibility(false);
	setState(State::Idle);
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

void DrillTool::updateInteraction(float dt)
{
	m_digActionPressed = (Controls::controlDown(Controls::PRIMARY) && IO::get()->getMouseMode() == DirectX::Mouse::MODE_RELATIVE);
	m_specialActionPressed = (Controls::controlPressed(Controls::PRIMARY_SPECIAL) && IO::get()->getMouseMode() == DirectX::Mouse::MODE_RELATIVE);
}

void DrillTool::reset()
{
}

void DrillTool::onInitilization()
{
	MeleeTool::onInitilization();

	std::shared_ptr<GameObject> springGlovePtr = getScene()->createNetworkGameObject(Scene::NetworkClass::NOT_SpringGlove);
	m_springGlove = std::static_pointer_cast<SpringGlove>(springGlovePtr);
	m_springGlove->init(getScene()->getPlayer().getClientId());
	m_springGlove->setVisibility(false);

	m_drillActive.setSound("drillActive");
	m_drillWindUp.setSound("drillWindUp");
	m_drillWindDown.setSound("drillWindDown");

	// update loadout quick view with info
	SupplyLoadoutQuickViewEvent event;
	event.toolType = SupplyLoadoutQuickViewEvent::MeleeTool;
	event.toolName = Localization::getWString(L"ui.tools.drill");
	event.controlsInfo.push_back(SupplyLoadoutQuickViewEvent::ControlSetupInfo {
		L"drill.svg",
			Localization::getWString(L"ui.tools.controls.drill.excavate"),
			(int)Controls::ControlFunction::PRIMARY,
			Localization::getWString(L"ui.tools.controls.drill.excavate_desc")
	});
	event.controlsInfo.push_back(SupplyLoadoutQuickViewEvent::ControlSetupInfo{
		L"Spring_Punch.svg",
			Localization::getWString(L"ui.tools.controls.drill.spring_punch"),
			(int)Controls::ControlFunction::PRIMARY_SPECIAL,
			Localization::getWString(L"ui.tools.controls.drill.spring_punch_desc")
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
	toolSettings.mineralDamage = 11.f; // damage per hit
	toolSettings.hitRange = 0.84f; // max raycast distance (used when raycasting against bugs)
	toolSettings.digRadius = 0.4f; // terrain destruction radius
	toolSettings.knockbackStrength = 1.f;
	MeleeTool::setStats(toolSettings);
}
