#pragma once
#include "GameObject.h"
#include "NetworkUtility.h"
#include "SoundEntity.h"

static const std::string powerupNames[PowerupType::LENGTH] =
{
	"Nuclear Bomb",
	"Drill Rocket",
	"Mineral Magnet"
};

class PowerupItem : public GameObject
{
private:
	PowerupType m_type = Nuke;
	SoundEntity m_sound_powerupActivate;

protected:
	ClientID m_owner = CLIENT_ID_NULL;
	bool m_finished = false;
	bool m_activated = false;
	bool m_blockRightTool = false;
	bool m_blockLeftTool = false;
	bool m_blockMovement = false;

	virtual void _draw(const float4x4& matrix) override = 0;

public:

	PowerupItem(PowerupType type);
	virtual ~PowerupItem();

	virtual void _update(double dt) override = 0;
	virtual DirectX::BoundingBox getLocalBoundingBox() const override;

	// Activates the effect of the powerup.
	virtual void activate();
	virtual void stop();

	// Returns true when the powerup is done and can be deleted.
	bool isFinished() const;
	// Returns true when the powerups gets acrivated until the effect is over.
	bool isActivated() const;
	// Block input and control of the rigth hand tool.
	bool isBlockingRightTool() const;
	// Block input and control of the left hand tool.
	bool isBlockingLeftTool() const;
	// Block input and control of the characters movement.
	bool isBlockingMovement() const;

	PowerupType getPowerupType() const;
};

