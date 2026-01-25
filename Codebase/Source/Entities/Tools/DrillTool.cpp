#include "pch.h"
#include "DrillTool.h"
#include "Scene.h"
#include "Controls.h"
#include "Localization.h"
#include "Worm.h"

void DrillTool::_draw(const float4x4& matrix)
{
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

	m_flamerFlames.draw();

	//m_debugDamageArea.draw();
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
	m_flamerFlames.update(dt);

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
			m_flamerTimer = 0.f;
			m_flamerFlames.setEmitingState(true);
			m_playerState.syncDrillFlamer(true);
			setState(State::Special);
			getScene()->getPlayer().triggerDigAnim(PlayerStateMachine::Animation::T_Pose, 1.f, RightArmAnimMode::Freeze);
			m_flamerIgnite.play();
			m_flamerActive.play();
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
	case State::Special:

		if (m_specialActionPressed)
		{
			flamerDealDamage(dt);
		}
		else
		{
			m_flamerFlames.setEmitingState(false);
			m_playerState.syncDrillFlamer(false);
			setState(State::Idle);
			getScene()->getPlayer().resetDigAnim();
			m_flamerActive.stop();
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

void DrillTool::flamerDealDamage(float dt)
{
	if (isHost())
	{
		Camera& camera = Graphics::getInstance()->getActiveCamera();
		PlayerClient& player = getScene()->getPlayer();
		float3 startPos = getPosition() + player.getRight() * 0.3f;
		float3 endPos = startPos + camera.getForward() * m_flamerRange;
		//float3 endPos = startPos + getForward() * .5f;

		m_flamerFlames.setPosition(startPos);
		m_flamerFlames.lookTo(camera.getForward());

		m_debugDamageArea.setPosition(startPos);
		m_debugDamageArea.lookTo(camera.getForward());

		m_flamerTimer += dt;
		if (m_flamerTimer >= m_flamer_hitInterval)
		{
			m_flamerTimer -= m_flamer_hitInterval;

			ClientID ownerId = player.getClientId();

			// damage players
			const std::vector<std::shared_ptr<PlayerState>>& players = *getScene()->getGameObjects<PlayerState>();
			for (int i = 0; i < players.size(); i++)
			{
				float3 playerPos = players[i]->getPlayerObject()->getPosition();
				if (SphereCylinderIntersection(startPos, endPos, m_flamerRadius, playerPos, 0.5f))
				{
					//ErrorLogger::log("Player ID; Owner ID " + std::to_string(players[i]->getClientId()) + " " + std::to_string(getOwner()));

					if (players[i]->getClientId() != ownerId)
					{
						players[i]->dealDamage(m_flamerDamage, ownerId, NetShared::DamageType::Pickaxe, float3::Zero);
						//ErrorLogger::log("------------------------ HIT ------------------------");
					}
				}
			}

			// damage worms
			const std::vector<std::shared_ptr<Worm>>& worms = *getScene()->getGameObjects<Worm>();
			for (size_t i = 0; i < worms.size(); i++)
				worms[i]->damageCylinder(startPos, endPos, m_flamerRadius, m_flamerDamage, ownerId);

		}
	}
}

void DrillTool::onEquipped()
{
}

void DrillTool::onUnequipped()
{
	m_digActionPressed = false;
	setState(State::Idle);
	m_drillTimer = 0.f;
	m_flamerTimer = 0.f;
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
	m_specialActionPressed = (Controls::controlDown(Controls::PRIMARY_SPECIAL) && IO::get()->getMouseMode() == DirectX::Mouse::MODE_RELATIVE);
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

	m_flamerIgnite.setSound("flamethrowerIgnite");
	m_flamerActive.setSound("flamethrowerActive");

	m_flamerFlames.link(getScene());
	m_flamerFlames.loadPreset("flamerFlames");
	m_flamerFlames.setEmitingState(false);

	m_debugDamageArea.load("cone.fbx");
	m_debugDamageArea.setScale(float3(m_flamerRadius, m_flamerRadius, m_flamerRange));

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
		L"drill.svg",
			Localization::getWString(L"ui.tools.controls.drill.flamer"),
			(int)Controls::ControlFunction::PRIMARY_SPECIAL,
			Localization::getWString(L"ui.tools.controls.drill.flamer_desc")
		});
	event.dispatch();
}

DrillTool::DrillTool(PlayerState& playerState)
	: MeleeTool(MeleeToolType::Drill),
	m_playerState(playerState)
{
	MeleeToolSettings toolSettings;
	toolSettings.sweepHitSphereRadius = 0.2f; // sweep sphere radius
	toolSettings.sweepOffset = 0.05f; // sweep offset from origin position
	toolSettings.sweepRange = 0.6f; // sweep distance
	toolSettings.damage = 10.f; // damage per hit
	toolSettings.hitRange = 0.84f; // max raycast distance (used when raycasting against bugs)
	toolSettings.digRadius = 0.4f; // terrain destruction radius
	toolSettings.knockbackStrength = 1.f;
	MeleeTool::setStats(toolSettings);
}
