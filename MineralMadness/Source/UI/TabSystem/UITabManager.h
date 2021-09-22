#pragma once
#include "_UIWidgets.h"
#include "UITabItem.h"

class UITabManager
{
private:
	std::vector<std::shared_ptr<UITabItem>> m_tabItems;
	std::vector<std::shared_ptr<Button>> m_tabButtons;
	int m_selectedTab;

	D2D1_RECT_F m_tabColumnStartPosition; // Defines the starting position for the column of tabs and size of the tab buttons
	D2D1_SIZE_F m_tabButtonSize;
	float m_tabPadding;

public:
	UITabManager(const D2D1_RECT_F& tabColumnStartPosition, float tabPadding = 20.0f);
	~UITabManager();

	void update(double dt);
	void draw();
	template<typename T> void push();
};

template<typename T>
inline void UITabManager::push()
{
	std::shared_ptr<T> tabItem = std::make_shared<T>();
	m_tabItems.push_back(tabItem);

	// When a menu opens the top tab will be selected by default
	if (m_tabItems.size() == 1)
		m_selectedTab = 0;

	// Set the position of the new tab button
	D2D1_RECT_F buttonDimensions = D2D1::Rect(
		m_tabColumnStartPosition.left,
		(m_tabButtonSize.height + m_tabPadding) * m_tabButtons.size() + m_tabColumnStartPosition.top,
		m_tabColumnStartPosition.right,
		(m_tabButtonSize.height + m_tabPadding) * m_tabButtons.size() + m_tabColumnStartPosition.top + m_tabButtonSize.height
	);

	// Get the attributes of the tab button
	std::shared_ptr<Button> button = std::make_shared<Button>(buttonDimensions, tabItem->getTitle());
	m_tabButtons.push_back(button);
	
}
