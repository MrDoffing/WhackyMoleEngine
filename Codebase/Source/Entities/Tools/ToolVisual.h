#pragma once
#include <variant>
#include "color.h"
#include "ToolTypes.h"

class DrawableAnimation;

class ToolVisual
{
	using DrawTransformFunc = std::function<float4x4(DrawableAnimation& player)>;

	std::string m_modelName;
	DrawableAnimation& m_playerRef;
	DrawTransformFunc m_matrixFunction;
	Color m_color;
public:
	ToolVisual(std::string modelName, DrawableAnimation& playerRef, DrawTransformFunc transformFunc);
	void draw() const;
	void setColor(Color color);

	static void drawStatic(std::variant<MeleeToolType, MovementToolType> tool, DrawableAnimation& playerRef, Color color);
};