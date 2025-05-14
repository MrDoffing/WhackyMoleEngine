#pragma once
#include "UIComponent.h"
#include "_UIWidgets.h"

class ScrollableContentList : public UIComponent
{
private:
	std::shared_ptr<UIClipRegion> m_listGroup;
	std::vector<std::shared_ptr<UIComponent>> m_items;
	std::shared_ptr<UIGroup> m_contentGroup; // contains the list of items

	float2 m_listSize; // visible list region
	float m_contentHeight = 0.f;

	// Scroll Resources
	std::shared_ptr<UIGroup> m_scrollHandleGroup;
	std::shared_ptr<UIRectangle> m_scrollHandleBackground;
	std::shared_ptr<UIRectangle> m_scrollHandleFront;
	std::shared_ptr<UIRectangle> m_scrollHandleShadow;
	const float m_scrollBackgroundWidth = 30;
	const float m_scrollBackgroundOutline = 3;
	const float m_scrollHandleWidth = 37;
	const float m_scrollHandleEdgeOffset = m_scrollHandleWidth / 2 + 10;
	const float m_scrollSpeed = 0.15f;
	float2 m_scrollBackgroundSize;
	float2 m_scrollHandleSize;

	float m_scrollOffset = 0;
	float m_scrollActualOffset = 0;
	bool m_scrollHandlePressed = false;
	float2 m_mouseClickPosition;
	float m_mouseClickScrollOffset = 0;

private:
	void scale() override {}
	void update() override {}
	void draw(const D2D1::Matrix3x2F& transform) override;
	void onRectChange(const D2D1_RECT_F& rect) override;

	bool checkMouseHover();

	D2D1_RECT_F getItemContentRect();

	void onListUpdate();

public:

	void setContentHeight(float height);
	float getContentHeight() const;

	void updateInteraction(double dt);

	void addItem(const std::shared_ptr<UIComponent>& component);
	void removeItem(const std::shared_ptr<UIComponent>& component);
	std::shared_ptr<UIComponent> getItem(size_t index) const;
	void clearItems();

	ScrollableContentList(GridPosition position = GridPosition());
};
