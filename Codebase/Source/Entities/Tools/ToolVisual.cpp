#include "pch.h"
#include "ToolVisual.h"

#include "DrawableAnimation.h"
#include "Drawablemesh.h"

// drawable tools
#include "PickaxeTool.h"
#include "DrillTool.h"
#include "JetpackTool.h"
#include "ShovelTool.h"

ToolVisual::ToolVisual(std::string modelName, DrawableAnimation& playerRef, DrawTransformFunc transformFunc)
	: m_modelName(modelName), m_playerRef(playerRef), m_matrixFunction(transformFunc)
{
}

void ToolVisual::draw() const
{
	auto matrix = m_matrixFunction(m_playerRef);
	DrawableMesh m;
	m.load(m_modelName);
	m.renderOutline(true);

	m.getOutline()->setColor(m_color.getRGB());
	m.getOutline()->setThickness(0.005f);
	m.getOutline()->hideBehindDepth(true);
	m.getOutline()->setFilledState(false);

	m.draw(matrix);
}

void ToolVisual::setColor(Color color)
{
	m_color = color;
}

bool supportsTool(std::variant<MeleeToolType, MovementToolType> tool)
{
	if (std::holds_alternative<MeleeToolType>(tool))
	{
		switch (std::get<MeleeToolType>(tool))
		{
		case MeleeToolType::Pickaxe:
		case MeleeToolType::Shovel:
		case MeleeToolType::Drill:
			return true;
		}
	}
	else if (std::holds_alternative<MovementToolType>(tool))
	{
		switch (std::get<MovementToolType>(tool))
		{
		case MovementToolType::Jetpack:
			return true;
		}
	}

	return false;
}

void ToolVisual::drawStatic(std::variant<MeleeToolType, MovementToolType> tool, DrawableAnimation& playerRef, Color color)
{
	if (!supportsTool(tool))
		return;

	std::string meshName;
	DrawTransformFunc func;

	if (std::holds_alternative<MeleeToolType>(tool))
	{
		switch (std::get<MeleeToolType>(tool))
		{
		case MeleeToolType::Pickaxe:
			meshName = "pickaxe.fbx";
			func = PickaxeTool::getDrawTransform;
			break;
		case MeleeToolType::Shovel:
			meshName = "shovel.fbx";
			func = ShovelTool::getDrawTransform;
			break;
		case MeleeToolType::Drill:
			meshName = "drill.fbx";
			func = DrillTool::getDrawTransform;
			break;
		}
	}
	else if (std::holds_alternative<MovementToolType>(tool))
	{
		switch (std::get<MovementToolType>(tool))
		{
		case MovementToolType::Jetpack:
			meshName = "jetpack.fbx";
			func = JetpackTool::getDrawTransform;
			break;
		}
	}

	ToolVisual toolVisual(meshName, playerRef, func);
	toolVisual.setColor(color);
	toolVisual.draw();
}