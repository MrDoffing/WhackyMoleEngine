#include "pch.h"
#include "PowerupDebugger.h"
#include "Scene.h"


void PowerupDebugger::givePowerup(PowerupType type)
{
	Scene& scene = *getScene();
	if (scene.getPlayer().pickupPowerup(type))
	{
		m_sound_pickup.play();

		// Dispatch pickup event
		Event_PickedUpPowerup pickUpPowerupEvent;
		pickUpPowerupEvent.type = type;
		pickUpPowerupEvent.clientId = scene.getPlayer().getClientId();
		pickUpPowerupEvent.dispatch();
	}
}


void PowerupDebugger::_draw(const float4x4& matrix)
{
}

void PowerupDebugger::_update(double dt)
{
}


DirectX::BoundingBox PowerupDebugger::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}


PowerupDebugger::PowerupDebugger() : GameObject(Identifier::GetClassID<PowerupDebugger>(), PhysicsType::None)
{
	m_sound_pickup.setSound("powerupPickup");

	for (unsigned int i = 0; i < PowerupType::LENGTH; i++)
	{
		m_powerupTypes.push_back((PowerupType)i);
	}

	
}

PowerupDebugger::~PowerupDebugger()
{
}


void PowerupDebugger::imGuiProperties()
{
	static std::string currentItem = m_selectedPowerupName;
	bool selected = false;

	if (ImGui::BeginCombo("Powerups", currentItem.c_str()))
	{
		for (unsigned int i = 0; i < PowerupType::LENGTH; i++)
		{
			selected = (currentItem == powerupNames[i]);
			if (ImGui::Selectable(powerupNames[i].c_str(), selected))
			{
				currentItem = powerupNames[i];
				m_selectedPowerupName = powerupNames[i];
				m_selectedPowerupType = (PowerupType)i;
			}
		}
		ImGui::EndCombo();
	}

	if (ImGui::Button("Get powerup"))
	{
		givePowerup(m_selectedPowerupType);
	}
}
