#include "pch.h"
#include "ExplosionTool.h"

// Tools
#include "DynamiteThrower.h"
#include "StickyThrower.h"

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
	case ExplosionToolType::Dynamite:
		toolPtr = std::make_unique<DynamiteThrower>();
		break;
	case ExplosionToolType::DetonableSticky:
		toolPtr = std::make_unique<StickyThrower>();
		break;
	default:
		LOG_WARNING("Failed creating tool. Invalid tool type!");
		break;
	}

	return toolPtr;
}
