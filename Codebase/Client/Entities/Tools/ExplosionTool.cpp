#include "pch.h"
#include "ExplosionTool.h"

// Tools
#include "DynamiteThrower.h"
#include "StickyThrower.h"
#include "RocketThrower.h"
#include "MagneticThrower.h"

DirectX::BoundingBox ExplosionTool::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

ExplosionToolType ExplosionTool::getToolType() const
{
	return m_toolType;
}

ExplosionTool::ExplosionTool(ExplosionToolType toolType)
	: GameObject(Identifier::GetClassID<ExplosionTool>(), PhysicsType::Static),
	m_toolType(toolType)
{
}

std::unique_ptr<ExplosionTool> CreateExplosionTool(ExplosionToolType toolType)
{
	std::unique_ptr<ExplosionTool> toolPtr;
	switch (toolType)
	{
	default:
		LOG_WARNING("Explosion Tool (" + std::to_string((UINT8)toolType) + ") not implemented! Creating default instead.");
		// Fall through
	case ExplosionToolType::Dynamite:
		toolPtr = std::make_unique<DynamiteThrower>();
		break;
	case ExplosionToolType::DetonableSticky:
		toolPtr = std::make_unique<StickyThrower>();
		break;
	case ExplosionToolType::RocketLauncher:
		toolPtr = std::make_unique<RocketThrower>();
		break;
	case ExplosionToolType::MagneticBomb:
		toolPtr = std::make_unique<MagneticThrower>();
		break;
	}

	return toolPtr;
}
