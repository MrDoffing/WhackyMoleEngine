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

void PlayerInformation::renderBombUI(double dt)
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

	float2 bombCoordinates = float2(baseCoordinates.x - m_bombExplosionIconOffset.x, baseCoordinates.y - m_bombExplosionIconOffset.y);
	m_bombExplosion = std::make_shared<SVGLoader>(GridPosition(bombCoordinates, m_bombExplosionSize, HorAlign::Right, VerAlign::Bottom), L"Playerinfo_Bomb_Explosion.svg");
	float2 bombTextCoordinates = float2(iconCoordinatesLeft.x - m_textPadding, iconCoordinatesLeft.y - m_textPadding);
	m_bombFuseText = std::make_shared<Text>(
		GridPosition(bombTextCoordinates, m_iconSize, HorAlign::Center, VerAlign::Center),
		UITextFormats::CreateFormat(
			UIFonts::GameUI::General,
			m_fontSize,
			DWRITE_TEXT_ALIGNMENT_CENTER,
			DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		L"5"
	);
	m_bombFuseText->setColor(UIPalette::V2::Red);
	m_explosionIcon->addChild(m_bombExplosion);
	m_explosionIcon->addChild(m_bombFuseText);
	//m_explosionIcon->addChild(m_bombExplosion);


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

void PlayerInformation::setMeeleTool(MeleeToolType tool)
{
	m_meleeTool = tool;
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

	if (m_explosionTool == ExplosionToolType::Dynamite) {
		this->renderBombUI(dt);
	}
}
