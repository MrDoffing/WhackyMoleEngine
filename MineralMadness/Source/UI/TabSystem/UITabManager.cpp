#include "pch.h"
#include "UITabManager.h"

UITabManager::UITabManager(const D2D1_RECT_F& tabColumnStartPosition, float tabPadding)
{
	// No tabs exist by default
	m_selectedTab = -1;
	
	m_tabPadding = tabPadding;
	m_tabColumnStartPosition = tabColumnStartPosition;

	m_tabButtonSize.height = m_tabColumnStartPosition.bottom - m_tabColumnStartPosition.top;
	m_tabButtonSize.width = m_tabColumnStartPosition.right - m_tabColumnStartPosition.left;
}

UITabManager::~UITabManager()
{
}

void UITabManager::update(double dt)
{
	// Buttons might need to be updated
	/*for (unsigned int i = 0; i < m_tabButtons.size(); i++)
		m_tabButtons[i]->update();*/

	for (unsigned int i = 0; i < m_tabButtons.size(); i++) 
	{
		// Check if a tab is pressed
		/*if (m_tabButtons[i].isPressed())
		{
			if (m_selectedTab != -1)
				m_tabItems[m_selectedTab]->deselect();
			m_selectedTab = i;
			m_tabItems[i]->select();
			break;
		}*/
	}

	// Might need to update the selected tab
	if (m_selectedTab != -1)
		m_tabItems[m_selectedTab]->update(dt);
}

void UITabManager::draw()
{
	for (unsigned int i = 0; i < m_tabButtons.size(); i++) 
		m_tabButtons[i]->render();

	if (m_selectedTab != -1)
		m_tabItems[m_selectedTab]->draw();
}
