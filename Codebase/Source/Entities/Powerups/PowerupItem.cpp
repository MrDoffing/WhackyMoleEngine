#include "pch.h"
#include "PowerupItem.h"
#include "GameplayEvents.h"



PowerupItem::PowerupItem(PowerupType type) : GameObject(Identifier::GetClassID<PowerupItem>(), PhysicsType::None)
{
	m_type = type;
	m_sound_powerupActivate.setSound("powerupActivate");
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
	m_sound_powerupActivate.play();
	m_activated = true;

	Event_PowerupActivated pickUpPowerupEvent;
	pickUpPowerupEvent.type = m_type;
	pickUpPowerupEvent.clientId = m_owner;
	pickUpPowerupEvent.dispatch();
}

void PowerupItem::stop()
{
	m_activated = false;
	m_finished = true;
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

