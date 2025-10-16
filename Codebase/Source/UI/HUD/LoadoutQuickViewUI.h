#pragma once
#include "UIComponent.h"
#include "UIGroup.h"
#include "UIEllipse.h"
#include "UIRectangle.h"
#include "Palette.h"
#include "Text.h"
#include "SVGLoader.h"
#include "UIEvents.h"

#include "Controls.h"

class LoadoutQuickViewUI : public UIComponent
{
private:
	std::shared_ptr<UIGroup> m_group;
	std::shared_ptr<UIGroup> m_group_meleeTool;
	std::shared_ptr<UIGroup> m_group_explosiveTool;
	std::shared_ptr<UIGroup> m_group_movementTool;

	std::shared_ptr<UIRectangle> m_background;
	std::shared_ptr<Text> m_backgroundHeader;

	std::shared_ptr<TextFormat> m_textFormat_header;
	std::shared_ptr<TextFormat> m_textFormat_large;
	std::shared_ptr<TextFormat> m_textFormat_largeCentered;
	std::shared_ptr<TextFormat> m_textFormat_medium;
	std::shared_ptr<TextFormat> m_textFormat_mediumCentered;
	std::shared_ptr<TextFormat> m_textFormat_small;
	std::shared_ptr<TextFormat> m_textFormat_smallCentered;

	const float m_animDuration = 0.5f;
	float m_animTimer = 0.f;

private:
	void refreshUI() override;
	void draw(const D2D1::Matrix3x2F& transform) override;

	void setupUI_ability(std::stack<UIGroup*>& groupQueue, float2 position, std::wstring svgIcon, std::wstring abilityName, Controls::ControlFunction function, std::wstring description);
	void setupUI_tool(std::stack<UIGroup*>& groupQueue, std::wstring toolHeader, const SupplyLoadoutQuickViewEvent& eventData);

public:

	void setInfo(const SupplyLoadoutQuickViewEvent& eventData);

	void activate();

	void update(float dt);

	LoadoutQuickViewUI(UIPosition UIPosition);
};