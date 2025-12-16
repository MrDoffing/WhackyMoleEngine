#pragma once
#include "NetworkUtility.h"
#include "SoundEntity.h"

static const std::string powerupNames[PowerupType::LENGTH] =
{
	"Nuclear Bomb",
	"Drill Rocket",
	"Mineral Magnet"
};

class PowerupItem
{
private:
	PowerupType m_type = Nuke;
	SoundEntity m_sound_powerupActivate;

protected:
	ClientID m_owner = CLIENT_ID_NULL;
	bool m_finished = false;
	bool m_activated = false;
	bool m_blockTools = false;
	bool m_blockMovement = false;

public:

	PowerupItem(PowerupType type);
	virtual ~PowerupItem();

	// Activates the effect of the powerup.
	virtual void activate();
	virtual void stop();

	// Called when the powerup is removed from the player (when finished).
	virtual void onRemove();

	// Returns true when the powerup is done and can be deleted.
	bool isFinished() const;
	// Returns true when the powerups gets acrivated until the effect is over.
	bool isActivated() const;
	// Block input and control of tools.
	bool isBlockingTools() const;
	// Block input and control of the characters movement.
	bool isBlockingMovement() const;

	PowerupType getPowerupType() const;
};

