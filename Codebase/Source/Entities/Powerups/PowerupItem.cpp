#include "pch.h"
#include "PowerupItem.h"



PowerupItem::PowerupItem(PowerupType type) : GameObject(Identifier::GetClassID<PowerupItem>(), PhysicsType::None)
{
	m_type = type;
}

PowerupItem::~PowerupItem()
{
}



DirectX::BoundingBox PowerupItem::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void PowerupItem::activate()
{
	m_activated = true;
}



bool PowerupItem::isFinished() const
{
	return m_finished;
}

bool PowerupItem::isActivated() const
{
	return m_activated;
}

bool PowerupItem::isBlockingRightTool() const
{
	return m_blockRightTool;
}

bool PowerupItem::isBlockingLeftTool() const
{
	return m_blockLeftTool;
}

bool PowerupItem::isBlockingMovement() const
{
	return m_blockMovement;
}



PowerupType PowerupItem::getPowerupType() const
{
	return m_type;
}

