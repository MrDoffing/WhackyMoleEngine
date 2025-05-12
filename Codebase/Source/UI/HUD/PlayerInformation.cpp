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
	//position update
}

void PlayerInformation::draw(const D2D1::Matrix3x2F& transform)
{
	m_UIRoot->render();
}

PlayerInformation::PlayerInformation() noexcept
{

}

void PlayerInformation::setMovementTool(MovementToolType tool)
{
	m_rightHand = tool;
	switch (tool)
	{
	case MovementToolType::Grapple:
		m_movementIcon->load(L"");
		break;
	case MovementToolType::Jetpack:
		m_movementIcon->load(L"");
		break;
	case MovementToolType::RocketJump:
		m_movementIcon->load(L"");
		break;
	}
}

void PlayerInformation::setMeeleTool(MeleeToolType tool)
{
	switch (tool)
	{
	case MeleeToolType::Pickaxe:
		m_meeleIcon->load(L"");
		break;
	case MeleeToolType::Shovel:
		m_meeleIcon->load(L"");
		break;
	case MeleeToolType::Drill:
		m_meeleIcon->load(L"");
		break;
	}
}

void PlayerInformation::setExplosionTool(ExplosionToolType tool)
{
	m_leftSecondHand = tool;
	switch (tool)
	{
		case ExplosionToolType::Dynamite:
			m_explosionIcon->load(L"");
			break;
		case ExplosionToolType::RocketLauncher:
			m_explosionIcon->load(L"");
			break;
		case ExplosionToolType::DetonableSticky:
			m_explosionIcon->load(L"");
			break;
		case ExplosionToolType::MagneticBomb:
			m_explosionIcon->load(L"");
			break;
	}
}
