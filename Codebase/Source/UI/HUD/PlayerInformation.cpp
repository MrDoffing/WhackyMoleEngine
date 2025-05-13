#include "pch.h"
#include "_UIWidgets.h"
#include "UITextFormats.h"
#include "NetworkUtility.h"
#include "PlayerInformation.h"
#include "Network.h"
#include "Controls.h"

void PlayerInformation::renderGrappleCharges()
{

}

void PlayerInformation::iconSelection()
{

}

void PlayerInformation::scale()
{
	//Will do later
}

void PlayerInformation::update()
{
	//position update?
}

void PlayerInformation::draw(const D2D1::Matrix3x2F& transform)
{
	m_UIRoot->render();
}

PlayerInformation::PlayerInformation() noexcept
{
	float2 screenSize((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);

	m_UIRoot = std::make_shared<UIGroup>();
	m_UIRoot->setTranslation(screenSize.x / 2.0f, screenSize.y);
	m_UIRoot->setIsRootParent(true);

	float2 baseCoordinates = float2(0.0f, - m_screenPaddingBottom);
	float2 baseLeftCoordinates = float2(baseCoordinates.x - m_miniBackgroundPadding, baseCoordinates.y);

	float2 iconCoordinatesLeft = float2(0.0f - m_IconCenterOffset, baseCoordinates.y - m_IconPaddingBottom);
	float2 miniIconCoordinatesLeft = float2(0.0f - m_IconCenterOffset - m_miniIconPaddingRight, baseCoordinates.y - m_miniIconPaddingBottom);

	float2 iconCoordinatesRight = float2(0.0f + m_IconCenterOffset, baseCoordinates.y - m_IconPaddingBottom);

	m_background = std::make_shared<SVGLoader>(GridPosition(baseCoordinates, m_backgroundSize, HorAlign::Center, VerAlign::Bottom), L"PlayerInformation_background.svg");
	m_UIRoot->addChild(m_background);
	m_backgroundLeftSecond = std::make_shared<SVGLoader>(GridPosition(baseLeftCoordinates, m_miniBackgroundSize, HorAlign::Right, VerAlign::Bottom), L"PlayerInfo_leftSecond.svg");
	m_background->addChild(m_backgroundLeftSecond);

	m_movementIcon = std::make_shared<SVGLoader>(GridPosition(iconCoordinatesRight, m_iconSize, HorAlign::Left, VerAlign::Bottom), L"Playerinfo_Jetpack.svg");
	m_meeleIcon = std::make_shared<SVGLoader>(GridPosition(iconCoordinatesLeft, m_iconSize, HorAlign::Right, VerAlign::Bottom), L"Playerinfo_Pickaxe.svg");
	m_meeleMiniIcon = std::make_shared<SVGLoader>(GridPosition(miniIconCoordinatesLeft, m_miniIconSize, HorAlign::Right, VerAlign::Bottom), L"Playerinfo_Pickaxe.svg");
	m_explosionIcon = std::make_shared<SVGLoader>(GridPosition(iconCoordinatesLeft, m_iconSize, HorAlign::Right, VerAlign::Bottom), L"Playerinfo_Bomb.svg");
	m_explosionMiniIcon = std::make_shared<SVGLoader>(GridPosition(miniIconCoordinatesLeft, m_miniIconSize, HorAlign::Right, VerAlign::Bottom), L"Playerinfo_Bomb.svg");

	m_meeleMiniIcon->setVisibility(false);
	m_explosionIcon->setVisibility(false);

	m_background->addChild(m_movementIcon);
	m_background->addChild(m_meeleIcon);
	m_background->addChild(m_explosionIcon);
	m_background->addChild(m_meeleMiniIcon);
	m_background->addChild(m_explosionMiniIcon);
}

void PlayerInformation::weaponSwitch()
{
	if (m_explosionIcon->isVisible())
	{
		m_explosionIcon->setVisibility(false);
		m_explosionMiniIcon->setVisibility(true);

		m_meeleIcon->setVisibility(true);
		m_meeleMiniIcon->setVisibility(false);
	}
	else {
		m_explosionIcon->setVisibility(true);
		m_explosionMiniIcon->setVisibility(false);

		m_meeleIcon->setVisibility(false);
		m_meeleMiniIcon->setVisibility(true);
	}
}

void PlayerInformation::setMovementTool(MovementToolType tool)
{
	m_rightHand = tool;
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

void PlayerInformation::setMeeleTool(MeleeToolType tool)
{
	switch (tool)
	{
	case MeleeToolType::Pickaxe:
		m_meeleIcon->load(L"Playerinfo_Pickaxe.svg");
		m_meeleMiniIcon->load(L"Playerinfo_Pickaxe.svg");
		break;
	case MeleeToolType::Shovel:
		m_meeleIcon->load(L"Playerinfo_Shovel.svg");
		m_meeleMiniIcon->load(L"Playerinfo_Shovel.svg");
		break;
	case MeleeToolType::Drill:
		m_meeleIcon->load(L"Playerinfo_Drill.svg");
		m_meeleMiniIcon->load(L"Playerinfo_Drill.svg");
		break;
	}
}

void PlayerInformation::setExplosionTool(ExplosionToolType tool)
{
	m_leftSecondHand = tool;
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
			m_explosionIcon->load(L"Playerinfo_Bomb.svg");
			m_explosionMiniIcon->load(L"Playerinfo_Bomb.svg");
			break;
		case ExplosionToolType::MagneticBomb:
			m_explosionIcon->load(L"Playerinfo_Bomb.svg");
			m_explosionMiniIcon->load(L"Playerinfo_Bomb.svg");
			break;
	}
}

void PlayerInformation::updatePlayerInformation(double dt)
{
	PlayerLoadoutInfo& loadoutInfo = Network::getInstance()->getPlayerLoadoutInfo();
	this->setExplosionTool(loadoutInfo.m_explosionToolType);
	this->setMeeleTool(loadoutInfo.m_meleeToolType);
	this->setMovementTool(loadoutInfo.m_movementToolType);

	if (Controls::controlPressed(Controls::INTERACT) || IO::scrollWheelDelta() != 0) {
		this->weaponSwitch(); // cycle weapon
	}
}
