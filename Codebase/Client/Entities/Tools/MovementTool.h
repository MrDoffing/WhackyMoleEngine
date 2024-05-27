#pragma once
#include "GameObject.h"
#include "ToolTypes.h"
#include "CharacterController.h"
#include "PlayerState.h"

/* Interface Class */
class MovementTool : public GameObject
{
private:
	const MovementToolType m_toolType;
	CharacterController& m_controller;
	PlayerState& m_playerState;

protected:
	virtual void _draw(const float4x4& matrix) override = 0;

public:
	virtual DirectX::BoundingBox getLocalBoundingBox() const override;

	MovementToolType getToolType() const;
	CharacterController& getController() const;
	PlayerState& getPlayerState() const;
	GameObject& getObject() const;
	// handles activation/deactivation of tool
	virtual void updateInteraction(double dt) = 0;
	// handles updating of tool
	virtual void _update(double dt) override = 0;
	// Resets tool back to default state.
	// Safely detach from external objects.
	// Use during player death.
	virtual void reset() = 0;
	// Specifies if tool movement is active. Tool will take control of character controller.
	virtual bool isMovementActive() const = 0;

	MovementTool(MovementToolType toolType, CharacterController& controller, PlayerState& playerState);
	virtual ~MovementTool() {}
};

std::unique_ptr<MovementTool> CreateMovementTool(MovementToolType toolType, CharacterController& controller, PlayerState& playerState);