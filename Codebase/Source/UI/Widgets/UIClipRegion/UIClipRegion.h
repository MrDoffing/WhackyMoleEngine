#pragma once
#include "UIComponent.h"

#define SHOW_LAYER_OUTLINE false // Debug purposes, use to show bounding region of layers

class UIClipRegion : public UIComponent
{
private:

private:
	void scale() override {}
	void update() override {}
	void draw(const D2D1::Matrix3x2F& transform) override;

public:

	void render(const D2D1::Matrix3x2F& parent = D2D1::Matrix3x2F::Identity()) override;

	UIClipRegion(const GridPosition& position = GridPosition());
};
