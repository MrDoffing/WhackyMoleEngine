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

	// Draw special ability: Spring Punch
	if (m_state == State::BoxingGlovePunch || m_state == State::BoxingGloveRetract)
	{
		float3 bonePos = getScene()->getPlayer().getAnimatedCharacter().getBonePosition(49);
		float3 forward = getScene()->getPlayer().getAnimatedCharacter().getForward();
		float3 right = getScene()->getPlayer().getAnimatedCharacter().getRight();
		float3 up = getScene()->getPlayer().getAnimatedCharacter().getUp();
		float3 offset = forward * 0.1f + up * -0.1f + right * -0.02f;

		// Spring
		m_springMesh.setScale(float3(1.0f, 1.0f, m_punchCurrentRange * m_springScaleFactor));
		m_springMesh.setPosition(bonePos + offset);
		m_springMesh.lookTo(forward);
		m_springMesh.draw();

		// Boxing glove
		m_boxingGloveMesh.setPosition(bonePos + offset + forward * m_punchCurrentRange);
		m_boxingGloveMesh.lookTo(forward);
		m_boxingGloveMesh.draw();
	}

	// Draw debug
	//m_debugDamageArea.setScale(float3(m_punchRadius, m_punchRadius, m_punchCurrentRange));
	//if (m_state == State::BoxingGlovePunch)
	//	m_debugDamageArea.draw();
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
			m_punchCurrentRange = 0.f;
			setState(State::BoxingGlovePunch);
			getScene()->getPlayer().triggerDigAnim(PlayerStateMachine::Animation::T_Pose, 1.f, RightArmAnimMode::Freeze);
			m_springBoing.play();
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
	case State::BoxingGlovePunch:
		if (m_boxingGlovePunchTimer < m_boxingGlovePunchDuration) {
			m_boxingGlovePunchTimer += dt;

			float progress = m_boxingGlovePunchTimer / m_boxingGlovePunchDuration;
			m_punchCurrentRange = springAnimation(progress) * m_punchMaxRange;

			if (punchHit(dt))
				m_boxingGlovePunch.play();
		}
		else {
			m_boxingGlovePunchTimer = 0.f;
			setState(State::BoxingGloveRetract);
		}
		break;
	case State::BoxingGloveRetract:
		if (m_boxingGloveRetractTimer < m_boxingGloveRetractDuration) {
			m_boxingGloveRetractTimer += dt;

			float progress =  Clamp(1 - m_boxingGloveRetractTimer / m_boxingGloveRetractDuration, 0.0f, 1.0f);
			m_punchCurrentRange = springAnimation(progress) * m_punchMaxRange;
		}
		else {
			m_boxingGloveRetractTimer = 0.f;
			setState(State::Idle);
			getScene()->getPlayer().resetDigAnim();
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

float DrillTool::springAnimation(float x)
{
	const float k = 25.f;
	float y = 1 - powf(2.71828f, -k * x);
	y = Clamp(y, 0.f, 1.0f);

	return y;
}

bool DrillTool::punchHit(float dt)
{
	bool hit = false;

	m_hitCheckTimer -= dt;
	if (m_hitCheckTimer <= 0.f)
	{
		m_hitCheckTimer = m_hitCheckInterval;

		if (isHost())
		{
			Camera& camera = Graphics::getInstance()->getActiveCamera();
			PlayerClient& player = getScene()->getPlayer();
			ClientID ownerId = player.getClientId();
			float3 camDir = camera.getForward();

			float3 startPos = getPosition() + player.getRight() * 0.3f;
			float3 endPos = startPos + float3(camDir.x, 0.f, camDir.z) * m_punchCurrentRange;

			float3 knockback = float3(camDir.x, 0.5f, camDir.z);
			knockback.Normalize();
			knockback *= m_punchKnockback;

			m_debugDamageArea.setPosition(startPos);
			m_debugDamageArea.lookTo(float3(camDir.x, 0.f, camDir.z));

			// damage players
			const std::vector<std::shared_ptr<PlayerState>>& players = *getScene()->getGameObjects<PlayerState>();
			for (int i = 0; i < players.size(); i++)
			{
				float3 playerPos = players[i]->getPlayerObject()->getPosition();
				if (SphereCylinderIntersection(startPos, endPos, m_punchRadius, playerPos, 0.5f))
				{
					if (players[i]->getClientId() != ownerId)
					{
						players[i]->dealDamage(m_punchDamage, ownerId, NetShared::DamageType::Pickaxe, knockback);
						hit = true;
					}
				}
			}

		}
	}

	return hit;
}

void DrillTool::onEquipped()
{
}

void DrillTool::onUnequipped()
{
	m_digActionPressed = false;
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

	m_drillActive.setSound("drillActive");
	m_drillWindUp.setSound("drillWindUp");
	m_drillWindDown.setSound("drillWindDown");
	m_boxingGlovePunch.setSound("boxingPunch");
	m_springBoing.setSound("spring");

	m_springMesh.load("spring.fbx");
	m_boxingGloveMesh.load("boxing_glove.fbx");
	m_debugDamageArea.load("cone.fbx");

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
