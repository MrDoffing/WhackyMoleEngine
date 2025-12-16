#include "pch.h"
#include "MovementTool.h"
#include "Controls.h"


// Tools
#include "GrappleTool.h"
#include "JetpackTool.h"
// #include "<RocketJump>"

DirectX::BoundingBox MovementTool::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

bool MovementTool::isEquipped() const
{
	return m_isEquipped;
}

void MovementTool::setEquipped(bool equipped)
{
	if (m_isEquipped != equipped) {
		m_isEquipped = equipped;
		if (m_isEquipped)
			onEquipped();
		else
			onUnequipped();
	}
}

MovementToolType MovementTool::getToolType() const
{
	return m_toolType;
}

CharacterController& MovementTool::getController() const
{
	return m_controller;
}

GameObject& MovementTool::getObject() const
{
	return m_controller.getObject();
}

void MovementTool::update(float dt)
{
	GameObject::update(dt);
	if (isEquipped() &&
		IO::get()->getMouseMode() == DirectX::Mouse::MODE_RELATIVE) // not in menu
	{
		updateInteraction(dt);
	}
}

PlayerState& MovementTool::getPlayerState() const
{
	return m_playerState;
}

MovementTool::MovementTool(MovementToolType toolType, CharacterController& controller, PlayerState& playerState)
	: GameObject(Identifier::GetClassID<MovementTool>(), PhysicsType::Static),
	m_toolType(toolType),
	m_controller(controller),
	m_playerState(playerState)
{

}

std::unique_ptr<MovementTool> CreateMovementTool(MovementToolType toolType, CharacterController& controller, PlayerState& playerState)
{
	std::unique_ptr<MovementTool> toolPtr;
	switch (toolType)
	{
	default:
		ErrorLogger::logWarning("Movement Tool (" + std::to_string((UINT8)toolType) + ") not implemented! Creating default instead.");
		// Fall through
	case MovementToolType::Grapple:
		toolPtr = std::make_unique<GrappleTool>(controller, playerState);
		break;
	case MovementToolType::Jetpack:
		toolPtr = std::make_unique<JetpackTool>(controller, playerState);
		break;
	case MovementToolType::RocketJump:
		toolPtr = std::make_unique<GrappleTool>(controller, playerState);
		break;
	}

	return toolPtr;
}
