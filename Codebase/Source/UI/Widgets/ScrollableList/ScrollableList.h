#pragma once
#include "UIComponent.h"
#include "_UIWidgets.h"

class ScrollableList : public UIComponent
{
private:
	std::shared_ptr<UIClipRegion> m_listGroup;
	std::vector<std::shared_ptr<UIComponent>> m_items;
	std::shared_ptr<UIGroup> m_contentGroup; // contains the list of items

	float2 m_listSize; // visible list region
	float2 m_contentSize; // entire region for all items

	// Scroll Resources
	std::shared_ptr<UIGroup> m_scrollHandleGroup;
	std::shared_ptr<PlainSquare> m_scrollHandleBackground;
	std::shared_ptr<PlainSquare> m_scrollHandleBackgroundOutline;
	std::shared_ptr<PlainSquare> m_scrollHandle;
	const float m_scrollhandleWidth = 15;
	const float m_scrollHandleOutline = 2;
	const float m_scrollHandleEdgeOffset = m_scrollhandleWidth / 2 + 10;
	const float m_scrollSpeed = 0.15f;
	float2 m_scrollHandleOuterSize;
	float2 m_scrollHandleSize;

	float m_scrollOffset = 0;
	bool m_scrollHandlePressed = false;
	float2 m_mouseClickPosition;
	float m_mouseClickScrollOffset = 0;

	// Selection Resources
	bool m_isListSelectable = true;
	std::shared_ptr<PlainSquare> m_selectionBackground;
	std::shared_ptr<PlainSquare> m_hoverBackground;
	const Color m_hoverBackgroundColor = Color(0xffffff, 0.2f);
	const Color m_selectedBackgroundColor = Color(0xffffff, 0.4f);
	int m_selectedItem = -1;
	int m_hoveredItem = -1;

	// list properties
	float m_verticalItemPadding = 0; // space between items
	float m_leftEdgePadding = 0;
	float m_rightEdgePadding = 0;
	float m_topEdgePadding = 0;
	float m_BottomEdgePadding = 0;

private:
	void scale() override {}
	void update() override {}
	void draw(const D2D1::Matrix3x2F& transform) override;
	void onRectChange(const D2D1_RECT_F& rect) override;

	bool checkMouseHover();
	static bool isPointInRect(D2D1_RECT_F rect, float2 point);

	float2 getListContentSize();

	void onListUpdate();

public:
	void setItemPadding(float padding);
	void setEdgePadding(float left = 0, float right = 0, float top = 0, float bottom = 0);
	void setListSelectable(bool state);

	void updateInteraction();

	void addItem(const std::shared_ptr<UIComponent>& component);
	void removeItem(const std::shared_ptr<UIComponent>& component);
	std::shared_ptr<UIComponent> getItem(size_t index) const;
	void clearItems();
	int getItemCount() const;

	void setSelectedIndex(int index = -1);
	int getSelectedIndex() const;

	ScrollableList(GridPosition position = GridPosition());
};
