#pragma once
#include "GameObject.h"
#include "PowerupItem.h"
#include "AudioController.h"
#include "SoundEntity.h"

class PowerupDebugger : public GameObject
{
private:
	std::vector<PowerupType> m_powerupTypes;
	PowerupType m_selectedPowerupType = PowerupType::Nuke;
	std::string m_selectedPowerupName = powerupNames[(int)PowerupType::Nuke];

	SoundEntity m_sound_pickup;

	void givePowerup(PowerupType type);

	void _draw(const float4x4& matrix) override;
	void _update(double dt) override;

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	PowerupDebugger();
	~PowerupDebugger();

	void imGuiProperties();
};

