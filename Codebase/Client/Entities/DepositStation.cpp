#include "pch.h"
#include "DepositStation.h"
#include "Events.h"
#include "Controls.h"
#include "Scene.h"

void DepositStation::sendIneractUIEvent()
{
	PlayerNearDepositStationEvent event;
	event.nearby = m_withinDistance;
	event.dispatch();
}

void DepositStation::_draw(const float4x4& matrix)
{

}

DepositStation::DepositStation() : GameObject(Identifier::GetClassID<DepositStation>())
{
	m_withinDistance = false;
    m_storedMinerals = 0;
    m_stationRadius = 1.0f;
}

DirectX::BoundingBox DepositStation::getLocalBoundingBox() const
{
    return DirectX::BoundingBox();
}

void DepositStation::update(double dt)
{
	// Calculate distance from player to deposit
	float depositDistance = DirectX::SimpleMath::Vector3::Distance(SceneItem::getScene()->m_player.getPosition(), this->getPosition());
	if (depositDistance <= m_stationRadius)
	{
		// If player is within range send out UI event
		if (!m_withinDistance) 
		{
			m_withinDistance = true;
			sendIneractUIEvent();
		}

		// If player presses interact and has minerals, store minerals
		if (Controls::controlPressed(Controls::INTERACT))
		{
			if (SceneItem::getScene()->m_player.getMinerals() > 0)
			{
				this->storeMinerals(SceneItem::getScene()->m_player.getMinerals());
				SceneItem::getScene()->m_player.setMinerals(0);
			}
			else
			{
				// Player could not deposit
			}
		}
	}
	else
	{
		if (m_withinDistance)
		{
			m_withinDistance = false;
			sendIneractUIEvent();
		}
	}
}

int DepositStation::getMineralAmount() const
{
    return m_storedMinerals;
}

void DepositStation::storeMinerals(int amount)
{
    m_storedMinerals = m_storedMinerals + amount;
}
