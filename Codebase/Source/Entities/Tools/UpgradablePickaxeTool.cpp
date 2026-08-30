#include "pch.h"
#include "UpgradablePickaxeTool.h"
#include "Scene.h"
#include "Controls.h"
#include "UIEvents.h"
#include "BoomerangPickaxe.h"
#include "Localization.h"

void UpgradablePickaxeTool::_draw(const float4x4& matrix)
{
	bool isThrowing = (m_state == State::Throwing_Active);
	if (!isThrowing) {
		float4x4 toolMatrix = getDrawTransform(getScene()->getPlayer().getAnimatedCharacter());
		Graphics::getInstance()->debugDraw_model("Pickaxe.fbx", toolMatrix, float3::One);
	}
}

float4x4 UpgradablePickaxeTool::getDrawTransform(DrawableAnimation& player)
{
	float4x4 boneMatrix = player.getBoneMatrix(49);
	float4x4 toolMatrix = float4x4::CreateRotationX(DirectX::XM_PI / 2) * boneMatrix;
	return toolMatrix;
}

void UpgradablePickaxeTool::_update(float dt)
{
	// update animation
	float preAnimationTime = m_hitAnim_timer;
	m_hitAnim_timer = Clamp<float>(m_hitAnim_timer + dt * m_hitAnim_speed, 0, m_hitAnim_fullDuration);

	// Update throw cooldown
	m_throwedCooldownTimer = max(m_throwedCooldownTimer - dt, 0.f);

	// update state
	switch (m_state)
	{
	case State::Idle: {
		if (m_digActionPressed) {
			setState(State::Digging);
			getScene()->getPlayer().triggerDigAnim(PlayerStateMachine::Animation::Pickaxe_Mining, m_hitAnim_speed);
			m_hitAnim_timer = 0.f; // reset
		}
		break;
	}
	case State::Digging: {
		// update strike state
		if (preAnimationTime < m_hitAnim_hitThreshold && m_hitAnim_timer >= m_hitAnim_hitThreshold) {
			// hit world
			hitWorld();
		}
		if (m_hitAnim_timer >= m_hitAnim_fullDuration) {
			if (m_digActionPressed) {
				m_hitAnim_timer = 0.f; // reset
				getScene()->getPlayer().triggerDigAnim(PlayerStateMachine::Animation::Pickaxe_Mining, m_hitAnim_speed);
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

void UpgradablePickaxeTool::onEvent(const Event* e)
{
	EventID id = e->getID();
	if (UpgradeEvent::getEventID() == id)
	{
		const UpgradeEvent* v = static_cast<const UpgradeEvent*>(e);
		MeleeToolSettings toolSettings = MeleeTool::getStats();
		switch (v->upgrade)
		{
		case UpgradeEvent::Upgrade::PickaxeRadius1:
			toolSettings.digRadius = 0.5f; // default: 0.4f
			break;
		case UpgradeEvent::Upgrade::PickaxeRadius2:
			toolSettings.digRadius = 0.625f;
			break;
		case UpgradeEvent::Upgrade::PickaxeRadius3:
			toolSettings.digRadius = 0.782f;
			break;
		case UpgradeEvent::Upgrade::PickaxeTier1:
			// default: VoxelBitMask::FullExceptBedrock() - VoxelSubType::Dirt_H2 - VoxelSubType::Dirt_H3 - VoxelSubType::Dirt_H4;
			toolSettings.voxelDestroyMask = VoxelBitMask::FullExceptBedrock() - VoxelSubType::Dirt_H3 - VoxelSubType::Dirt_H4;
			break;
		case UpgradeEvent::Upgrade::PickaxeTier2:
			toolSettings.voxelDestroyMask = VoxelBitMask::FullExceptBedrock() - VoxelSubType::Dirt_H4;
			break;
		case UpgradeEvent::Upgrade::PickaxeTier3:
			toolSettings.voxelDestroyMask = VoxelBitMask::FullExceptBedrock();
			break;
		case UpgradeEvent::Upgrade::PickaxeSpeed1:
			break;
		case UpgradeEvent::Upgrade::PickaxeSpeed2:
			break;
		case UpgradeEvent::Upgrade::PickaxeSpeed3:
			break;
		}
		MeleeTool::setStats(toolSettings);
	}
}

void UpgradablePickaxeTool::setState(State state)
{
	m_state = state;
}

void UpgradablePickaxeTool::onEquipped()
{

}

void UpgradablePickaxeTool::onUnequipped()
{
	m_digActionPressed = false;
	// Note: To remove exploitation of reseting throw cooldown, tool isnt reset for specific cases.
	bool isThrowingState = (m_state == State::Throwing_Active);
	if (!isThrowingState)
		setState(State::Idle);
}

bool UpgradablePickaxeTool::isActive() const
{
	return m_state != State::Idle;
}

void UpgradablePickaxeTool::updateInteraction(float dt)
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

void UpgradablePickaxeTool::reset()
{
}

void UpgradablePickaxeTool::onInitilization()
{
	MeleeTool::onInitilization();

	// update loadout quick view with info
	SupplyLoadoutQuickViewEvent event;
	event.toolType = SupplyLoadoutQuickViewEvent::MeleeTool;
	event.toolName = Localization::getWString(L"ui.tools.pickaxe");
	event.controlsInfo.push_back(SupplyLoadoutQuickViewEvent::ControlSetupInfo{
		L"pickaxe.svg",
			Localization::getWString(L"ui.tools.controls.pickaxe.swing"),
			(int)Controls::ControlFunction::PRIMARY,
			Localization::getWString(L"ui.tools.controls.pickaxe.swing_desc")
		});
	event.controlsInfo.push_back(SupplyLoadoutQuickViewEvent::ControlSetupInfo{
		L"pickaxe.svg",
			Localization::getWString(L"ui.tools.controls.pickaxe.throw"),
			(int)Controls::ControlFunction::PRIMARY_SPECIAL,
			Localization::getWString(L"ui.tools.controls.pickaxe.throw_desc")
		});
	event.dispatch();
}

UpgradablePickaxeTool::UpgradablePickaxeTool()
	: MeleeTool(MeleeToolType::UpgradablePickaxe)
{
	EventListener::attach<UpgradeEvent>();

	MeleeToolSettings toolSettings;
	toolSettings.sweepHitSphereRadius = 0.2f; // sweep sphere radius
	toolSettings.sweepOffset = 0.05f; // sweep offset from origin position
	toolSettings.sweepRange = 0.6f; // sweep distance
	toolSettings.damage = 30.f; // damage per hit
	toolSettings.mineralDamage = 11.f; // damage per hit
	toolSettings.hitRange = 0.84f; // max raycast distance (used when raycasting against bugs)
	toolSettings.digRadius = 0.4f; // terrain destruction radius
	toolSettings.knockbackStrength = 2.f;
	toolSettings.voxelDestroyMask = VoxelBitMask::FullExceptBedrock() - VoxelSubType::Dirt_H2 - VoxelSubType::Dirt_H3 - VoxelSubType::Dirt_H4;
	MeleeTool::setStats(toolSettings);
}

