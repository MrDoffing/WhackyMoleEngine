#include "pch.h"
#include "_UIWidgets.h"
#include "NetworkUtility.h"
#include "PlayerInformation.h"
#include "Network.h"

void PlayerInformation::updateWeaponAbilityKey()
{
	if (m_activeTool == WeaponSwitchEvent::ActiveTool::ExplosiveTool && m_explosionTool == ExplosionToolType::DetonableSticky && m_nrOfDetonablesLeft == 0)
		m_weaponAbility->setControlFunction(Controls::PRIMARY_SPECIAL);
	else
		m_weaponAbility->setControlFunction(Controls::PRIMARY);
}

void PlayerInformation::renderGrappleCharges()
{

}

void PlayerInformation::onEvent(const Event* e)
{
	UIComponent::onEvent(e);

	EventID id = e->getID();
	if (BombFuseAndExplosionEvent::getEventID() == id)
	{
		const BombFuseAndExplosionEvent* data = static_cast<const BombFuseAndExplosionEvent*>(e);
		m_detonationCountDown = data->detonationCountDown;
		m_ignited = true;
	}
	else if (WeaponSwitchEvent::getEventID() == id) {
		const WeaponSwitchEvent* data = static_cast<const WeaponSwitchEvent*>(e);
		m_activeTool = data->activeTool;

		updateWeaponAbilityKey();
	}
	else if (DetonableInfoEvent::getEventID() == id) {
		const DetonableInfoEvent* data = static_cast<const DetonableInfoEvent*>(e);
		m_nrOfDetonablesLeft = data->nrOfDetonablesLeft;
		
		updateWeaponAbilityKey();
	}
}

void PlayerInformation::refreshUI()
{
	//position update?
}

PlayerInformation::PlayerInformation() noexcept
{
	attach<BombFuseAndExplosionEvent>();
	attach<WeaponSwitchEvent>();
	attach<DetonableInfoEvent>();

	m_UIRoot = std::make_shared<UIGroup>();
	UINode::addChild(m_UIRoot);

	float2 baseLeftCoordinates = m_miniBackgroundPadding;

	float2 iconCoordinatesLeft = float2(0.0f - m_IconCenterOffset, -m_IconPaddingBottom);
	float2 miniIconCoordinatesLeft = float2(0.0f - m_IconCenterOffset - m_miniIconPaddingRight, -m_miniIconPaddingBottom);

	float2 iconCoordinatesRight = float2(0.0f + m_IconCenterOffset, -m_IconPaddingBottom);

	m_background = std::make_shared<SVGLoader>(UIPosition(float2::Zero, m_backgroundSize, HorAlign::Center, VerAlign::Center), L"PlayerInformation_background.svg");
	m_UIRoot->addChild(m_background);
	m_backgroundLeftSecond = std::make_shared<SVGLoader>(UIPosition(baseLeftCoordinates, m_miniBackgroundSize, HorAlign::Right, VerAlign::Bottom), L"PlayerInfo_leftSecond.svg");
	m_background->addChild(m_backgroundLeftSecond);

	m_movementIcon = std::make_shared<SVGLoader>(UIPosition(iconCoordinatesRight, m_iconSize, HorAlign::Center, VerAlign::Center), L"Playerinfo_Jetpack.svg");
	m_meleeIcon = std::make_shared<SVGLoader>(UIPosition(iconCoordinatesLeft, m_iconSize, HorAlign::Center, VerAlign::Center), L"Playerinfo_Pickaxe.svg");
	m_meleeMiniIcon = std::make_shared<SVGLoader>(UIPosition(miniIconCoordinatesLeft, m_miniIconSize, HorAlign::Center, VerAlign::Center), L"Playerinfo_Pickaxe.svg");
	m_explosionIcon = std::make_shared<SVGLoader>(UIPosition(iconCoordinatesLeft, m_iconSize, HorAlign::Center, VerAlign::Center), L"Playerinfo_Bomb.svg");
	m_explosionMiniIcon = std::make_shared<SVGLoader>(UIPosition(miniIconCoordinatesLeft, m_miniIconSize, HorAlign::Center, VerAlign::Center), L"Playerinfo_Bomb.svg");

	m_bombExplosion = std::make_shared<SVGLoader>(UIPosition(iconCoordinatesLeft, m_bombExplosionSize, HorAlign::Center, VerAlign::Center), L"Playerinfo_Bomb_Explosion.svg");
	float2 bombTextCoordinates = iconCoordinatesLeft;
	m_bombFuseText = std::make_shared<Text>(
		UIPosition(bombTextCoordinates, m_iconSize, HorAlign::Center, VerAlign::Center),
		UITextFormats::CreateFormat(
			UIFonts::GameUI::General(),
			m_fontSize,
			DWRITE_TEXT_ALIGNMENT_CENTER,
			DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		L"5"
	);
	m_bombFuseText->setColor(UIPalette::V2::Red);

	m_weaponSwitch = std::make_shared<keyIcon>(miniIconCoordinatesLeft + float2(10.f, 50.f), keyIcon::ButtonSize::SMALL, Controls::ControlFunction::INTERACT, ConsoleType::DYNAMIC);
	m_movementAbility = std::make_shared<keyIcon>(iconCoordinatesRight + float2(-10.f, 90.f), keyIcon::ButtonSize::MEDIUM, Controls::ControlFunction::MOVEMENT, ConsoleType::DYNAMIC);
	m_weaponAbility = std::make_shared<keyIcon>(iconCoordinatesLeft + float2(10.f, 90.f), keyIcon::ButtonSize::MEDIUM, Controls::ControlFunction::PRIMARY, ConsoleType::DYNAMIC);
	m_scannerAbility = std::make_shared<keyIcon>(float2::Zero, keyIcon::ButtonSize::SMALL, Controls::ControlFunction::PRIMARY, ConsoleType::DYNAMIC);

	m_meleeMiniIcon->setVisibility(false);
	m_explosionIcon->setVisibility(false);
	m_bombExplosion->setVisibility(false);
	m_bombFuseText->setVisibility(false);

	m_background->addChild(m_movementIcon);
	m_background->addChild(m_meleeIcon);
	m_background->addChild(m_explosionIcon);
	m_background->addChild(m_meleeMiniIcon);
	m_background->addChild(m_explosionMiniIcon);
	m_background->addChild(m_bombExplosion);
	m_background->addChild(m_bombFuseText);

	m_background->addChild(m_weaponSwitch);
	m_background->addChild(m_movementAbility);
	m_background->addChild(m_weaponAbility);
	m_background->addChild(m_scannerAbility);
}

void PlayerInformation::setMovementTool(MovementToolType tool)
{
	m_MovementTool = tool;
	switch (tool)
	{
	case MovementToolType::Grapple:
		m_movementIcon->load(L"Playerinfo_Grabble.svg");
		break;
	case MovementToolType::Jetpack:
		m_movementIcon->load(L"Playerinfo_Jetpack.svg");
		break;
	case MovementToolType::RocketJump:
		m_movementIcon->load(L"Playerinfo_RocketJump.svg");
		break;
	}
}

void PlayerInformation::setMeleeTool(MeleeToolType tool)
{
	m_meleeTool = tool;
	switch (tool)
	{
	case MeleeToolType::Pickaxe:
		m_meleeIcon->load(L"Playerinfo_Pickaxe.svg");
		m_meleeMiniIcon->load(L"Playerinfo_Pickaxe.svg");
		break;
	case MeleeToolType::Shovel:
		m_meleeIcon->load(L"Playerinfo_Shovel.svg");
		m_meleeMiniIcon->load(L"Playerinfo_Shovel.svg");
		break;
	case MeleeToolType::Drill:
		m_meleeIcon->load(L"Playerinfo_Drill.svg");
		m_meleeMiniIcon->load(L"Playerinfo_Drill.svg");
		break;
	case MeleeToolType::Vacuum:
		m_meleeIcon->load(L"Playerinfo_Pickaxe.svg");
		m_meleeMiniIcon->load(L"Playerinfo_Pickaxe.svg");
		break;
	}
}

void PlayerInformation::setExplosionTool(ExplosionToolType tool)
{
	m_explosionTool = tool;
	switch (tool)
	{
	case ExplosionToolType::Dynamite:
		m_explosionIcon->load(L"Playerinfo_Bomb.svg");
		m_explosionMiniIcon->load(L"Playerinfo_Bomb.svg");
		break;
	case ExplosionToolType::RocketLauncher:
		m_explosionIcon->load(L"Playerinfo_Firework.svg");
		m_explosionMiniIcon->load(L"Playerinfo_Firework.svg");
		break;
	case ExplosionToolType::DetonableSticky:
		m_explosionIcon->load(L"Playerinfo_Detonable.svg");
		m_explosionMiniIcon->load(L"Playerinfo_Detonable.svg");
		break;
	case ExplosionToolType::MagneticBomb:
		m_explosionIcon->load(L"Playerinfo_Magnetic.svg");
		m_explosionMiniIcon->load(L"Playerinfo_Magnetic.svg");
		break;
	}
}

void PlayerInformation::updatePlayerInformation(float dt)
{
	PlayerLoadoutInfo& loadoutInfo = Network::getInstance()->getPlayerLoadoutInfo();
	this->setExplosionTool(loadoutInfo.m_explosionToolType);
	this->setMeleeTool(loadoutInfo.m_meleeToolType);
	this->setMovementTool(loadoutInfo.m_movementToolType);

	// Dynamite specific behaviour
	if (m_explosionTool == ExplosionToolType::Dynamite) {
		if (m_ignited) {
			m_detonationCountDown = max(m_detonationCountDown - dt, 0.f);

			std::stringstream stream;
			stream << std::fixed << std::setprecision(1) << m_detonationCountDown;
			m_bombFuseText->setText(stream.str());

			if (m_detonationCountDown <= 0.0f) {
				m_explosionAnimationTimer = m_explosionAnimationDuration;
				m_ignited = false;
			}
			else {
				m_explosionAnimationTimer = 0.f;
			}
		}
		else {
			if (m_explosionAnimationTimer > 0.0f)
				m_explosionAnimationTimer = max(m_explosionAnimationTimer - dt, 0.f);
		}
	}
	// Handle icon visibility
	switch (m_activeTool)
	{
	case WeaponSwitchEvent::ActiveTool::MeleeTool: {
		m_explosionIcon->setVisibility(false);
		m_explosionMiniIcon->setVisibility(true);

		m_meleeIcon->setVisibility(true);
		m_meleeMiniIcon->setVisibility(false);

		m_bombExplosion->setVisibility(false);
		m_bombFuseText->setVisibility(false);
	} break;
	case WeaponSwitchEvent::ActiveTool::ExplosiveTool: {
		m_explosionIcon->setVisibility(true);
		m_explosionMiniIcon->setVisibility(false);

		m_meleeIcon->setVisibility(false);
		m_meleeMiniIcon->setVisibility(true);

		if (m_explosionTool == ExplosionToolType::Dynamite) {
			const bool explosionIconActive = m_explosionAnimationTimer > 0.f;
			m_bombExplosion->setVisibility(explosionIconActive);
			m_bombFuseText->setVisibility(m_ignited);
			m_explosionIcon->setVisibility(!explosionIconActive);
		}
		else {
			m_bombExplosion->setVisibility(false);
			m_bombFuseText->setVisibility(false);
		}
	} break;
	}

	m_weaponSwitch->updateKey();
	m_movementAbility->updateKey();
	m_weaponAbility->updateKey();
	m_scannerAbility->updateKey();
}
