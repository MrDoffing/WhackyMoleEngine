#include "pch.h"
#include "ExplosionTool.h"
#include "Controls.h"
// Tools
#include "DynamiteThrower.h"
#include "StickyThrower.h"
#include "RocketThrower.h"
#include "MagneticThrower.h"
#include "UpgradableDynamiteThrower.h"

void ExplosionTool::update(float dt)
{
	GameObject::update(dt);
	if (isEquipped() &&
		IO::get()->getMouseMode() == DirectX::Mouse::MODE_RELATIVE) // not in menu
	{
		updateInteraction(dt);
	}
}

DirectX::BoundingBox ExplosionTool::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

bool ExplosionTool::isEquipped() const
{
	return m_isEquipped;
}

void ExplosionTool::setEquipped(bool equipped)
{
	if (m_isEquipped != equipped) {
		m_isEquipped = equipped;
		if (m_isEquipped)
			onEquipped();
		else
			onUnequipped();
	}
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
		ErrorLogger::logWarning("Explosion Tool (" + std::to_string((UINT8)toolType) + ") not implemented!");
		break;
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
	case ExplosionToolType::UpgradableDynamite:
		toolPtr = std::make_unique<UpgradableDynamiteThrower>();
		break;
	}

	return toolPtr;
}
