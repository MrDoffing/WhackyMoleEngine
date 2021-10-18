#include "pch.h"
#include "DepositStation.h"

void DepositStation::_draw(const float4x4& matrix)
{

}

DepositStation::DepositStation() : GameObject(Identifier::GetClassID<DepositStation>())
{
    m_storedMinerals = 0;
    m_stationRadius = 1.0f;
}

DirectX::BoundingBox DepositStation::getLocalBoundingBox() const
{
    return DirectX::BoundingBox();
}

void DepositStation::update(double dt)
{
	for (size_t i = 0; i < m_scene.m_banks.size(); i++)
	{
		// If player is within distance of a bank
		float bankDistance = DirectX::SimpleMath::Vector3::Distance(m_scene.m_player.getPosition(), m_scene.m_banks[i].getPosition());
		if (bankDistance <= m_scene.m_banks[i].getBankRadius())
		{
			// And player interacts with bank, store minerals
			if (Controls::controlPressed(Controls::ControlFunction::INTERACT) && m_scene.m_player.getMinerals() != 0)
			{
				m_scene.m_banks[i].storeMinerals(m_scene.m_player.getMinerals());
				m_scene.m_player.setMinerals(0);
			}
		}
	}
}

float DepositStation::getStationDepositRadius() const
{
    return m_stationRadius;
}

int DepositStation::getMineralAmount() const
{
    return m_storedMinerals;
}

void DepositStation::storeMinerals(int amount)
{
    m_storedMinerals = m_storedMinerals + amount;
}
