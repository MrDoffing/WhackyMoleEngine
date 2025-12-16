#include "pch.h"
#include "ScrollableList.h"

void ScrollableList::refreshUI()
{
	D2D1_RECT_F rect = m_UIPosition.getRect();
	m_listSize = float2(rect.right - rect.left, rect.bottom - rect.top);

	m_listGroup->setTranslation(rect.left, rect.top);
	m_listGroup->setUIPosition(UIPosition(float2(), m_listSize, HorAlign::Left, VerAlign::Top));
	m_scrollHandleGroup->setTranslation(m_listSize.x - m_scrollHandleEdgeOffset, m_listSize.y / 2);
	m_scrollHandleOuterSize = float2(m_scrollhandleWidth, m_listSize.y - 20);
	m_scrollHandleSize = m_scrollHandleOuterSize - float2(m_scrollHandleOutline, m_scrollHandleOutline) * 2;
	m_scrollHandleBackgroundOutline->setUIPosition(UIPosition(float2(), m_scrollHandleOuterSize, HorAlign::Center, VerAlign::Center));
	m_scrollHandleBackground->setUIPosition(UIPosition(float2(), m_scrollHandleSize, HorAlign::Center, VerAlign::Center));
}

void ScrollableList::draw(const D2D1::Matrix3x2F& transform)
{
	// DEBUG code (shows clip region)
	//this->setBrush(0x4DA24A, 1.0f);
	//Graphics2D::FillRectangle(m_UIPosition.getRect(), m_brush.Get());
}

bool ScrollableList::checkMouseHover()
{
	if (!isVisible())
		return false;
	D2D1_RECT_F rect = getUIPosition().getRect();
	float2 relativeMP = UIComponent::getRelativeMousePosition();
	return relativeMP.x > rect.left
		&& relativeMP.x < rect.right
		&& relativeMP.y > rect.top
		&& relativeMP.y < rect.bottom
		&& IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE;
}

bool ScrollableList::isPointInRect(D2D1_RECT_F rect, float2 point)
{
	return point.x > rect.left
		&& point.x < rect.right
		&& point.y > rect.top
		&& point.y < rect.bottom;
}

float2 ScrollableList::getListContentSize()
{
	float listheight = 0;
	float listWidth = 0;
	for (size_t i = 0; i < m_items.size(); i++)
	{
		D2D1_RECT_F rect = m_items[i]->getUIPosition().getRect();
		listheight += rect.bottom - rect.top;
		listWidth = max(listWidth, rect.right - rect.left);
	}
	listheight += (float)(m_items.size() - 1) * m_verticalItemPadding;
	listheight += m_topEdgePadding + m_BottomEdgePadding;
	return float2(listWidth, listheight);
}

void ScrollableList::onListUpdate()
{
	m_contentSize = getListContentSize();

	// update scroll widget
	float scrollHandleFactor = Clamp<float>(m_listSize.y / m_contentSize.y, 0, 1);
	m_scrollHandle->setUIPosition(UIPosition(float2(), float2(m_scrollHandleSize.x, m_scrollHandleSize.y * scrollHandleFactor), HorAlign::Center, VerAlign::Top));

	// limit hover and select
	if (m_hoveredItem != -1)
		m_hoveredItem = Clamp<int>(m_hoveredItem, 0, (int)(m_items.size() - 1));
	if (m_selectedItem != -1)
		m_selectedItem = Clamp<int>(m_selectedItem, 0, (int)(m_items.size() - 1));
}

void ScrollableList::setItemPadding(float padding)
{
	m_verticalItemPadding = padding;
}

void ScrollableList::setEdgePadding(float left, float right, float top, float bottom)
{
	m_leftEdgePadding = left;
	m_rightEdgePadding = right;
	m_topEdgePadding = top;
	m_BottomEdgePadding = bottom;
}

void ScrollableList::setListSelectable(bool state)
{
	m_isListSelectable = state;
}

void ScrollableList::updateInteraction()
{
	bool isHoveringList = checkMouseHover();
	bool updateScrollHandle =
		(m_contentSize.y > m_listSize.y) && // if content greater than list capacity
		(m_contentSize.x > 0 && m_contentSize.y > 0) && // if content size non zero
		(m_listSize.x > 0 && m_listSize.y > 0); // if list size non zero
	if (!updateScrollHandle) {
		m_scrollHandleGroup->setVisibility(false);
		m_scrollOffset = 0; // reset scroll offset (cant scroll in current state)
	}
	else {
		m_scrollHandleGroup->setVisibility(true);

		// handle mouse scrolling
		if (isHoveringList) {
			int scrollSteps = IO::scrollWheelDelta();
			if (scrollSteps != 0) {
				m_scrollOffset += (float)scrollSteps * m_scrollSpeed;
			}
		}
		// Handle scrollbar dragging
		m_scrollHandle->checkMouseClick(); // updates hover color
		if (m_scrollHandle->checkMouseHover() && IO::mousePressed(IO::LEFT)) {
			if (!m_scrollHandlePressed) {
				m_scrollHandlePressed = true;
				m_mouseClickPosition = UIComponent::getRelativeMousePosition();
				m_mouseClickScrollOffset = m_scrollOffset;
			}
		}
		if (m_scrollHandlePressed) {
			float2 mousePos = UIComponent::getRelativeMousePosition();
			float mouseYDiff = mousePos.y - m_mouseClickPosition.y;
			float mouseYScrollFactor = -mouseYDiff / m_listSize.y;
			m_scrollOffset = m_mouseClickScrollOffset + mouseYScrollFactor * m_contentSize.y;

			if (IO::mouseReleased(IO::LEFT)) {
				m_scrollHandlePressed = false;
			}
		}

		// limit scroll offset
		float allowedScroll = min(m_listSize.y - m_contentSize.y, 0);
		m_scrollOffset = Clamp<float>(m_scrollOffset, allowedScroll, 0.f);

		// update scroll handle position
		float scrollbarFactor = Clamp(-m_scrollOffset / m_contentSize.y, 0.f, 1.f);
		m_scrollHandle->setTranslation(0, m_scrollHandleSize.y * Map(scrollbarFactor, 0, 1, -0.5f, 0.5f));
	}

	// update item position
	float2 itemPos = float2(m_leftEdgePadding, m_topEdgePadding + m_scrollOffset);
	for (size_t i = 0; i < m_items.size(); i++)
	{
		m_items[i]->setTranslation(itemPos);
		D2D1_RECT_F rect = m_items[i]->getUIPosition().getRect();
		itemPos.y += (rect.bottom - rect.top) + m_verticalItemPadding;
	}

	// update hover and select
	if (m_isListSelectable) {
		m_hoveredItem = -1;
		if (!m_scrollHandlePressed && isHoveringList) {
			for (size_t i = 0; i < m_items.size(); i++)
			{
				D2D1_RECT_F itemRect = m_items[i]->getUIPosition().getRect();
				D2D1_RECT_F triggerRect = D2D1::RectF(0, itemRect.top - m_verticalItemPadding / 2, m_listSize.x, itemRect.bottom + m_verticalItemPadding / 2);
				float2 relativeMousePos = m_items[i]->getRelativeMousePosition();
				bool hover = isPointInRect(triggerRect, relativeMousePos);
				if (hover)
					m_hoveredItem = (int)i;
			}
			if (IO::mousePressed(IO::LEFT)) {
				m_selectedItem = (m_selectedItem == m_hoveredItem ? -1 : m_hoveredItem);
			}
		}
		if (m_hoveredItem != -1 && m_hoveredItem != m_selectedItem) {
			D2D1_RECT_F rect = m_items[m_hoveredItem]->getUIPosition().getRect();
			float2 hoveredItemPos = m_items[m_hoveredItem]->getTranslation();
			m_hoverBackground->setVisibility(true);
			m_hoverBackground->setTranslation(0, hoveredItemPos.y + (rect.bottom - rect.top) / 2); // ignore x-axis
			m_hoverBackground->setUIPosition(UIPosition(float2(), float2(m_listSize.x, (rect.bottom - rect.top) + m_verticalItemPadding), HorAlign::Left, VerAlign::Center));
		}
		else {
			m_hoverBackground->setVisibility(false);
		}
		if (m_selectedItem != -1) {
			m_selectionBackground->setVisibility(true);
			D2D1_RECT_F rect = m_items[m_selectedItem]->getUIPosition().getRect();
			float2 selectedItemPos = m_items[m_selectedItem]->getTranslation();
			m_selectionBackground->setTranslation(0, selectedItemPos.y + (rect.bottom - rect.top) / 2); // ignore x-axis
			m_selectionBackground->setUIPosition(UIPosition(float2(), float2(m_listSize.x, (rect.bottom - rect.top) + m_verticalItemPadding), HorAlign::Left, VerAlign::Center));
		}
		else {
			m_selectionBackground->setVisibility(false);
		}
	}
}

void ScrollableList::addItem(const std::shared_ptr<UIComponent>& component)
{
	m_contentGroup->addChild(component);
	m_items.push_back(component);

	onListUpdate();
}

void ScrollableList::removeItem(const std::shared_ptr<UIComponent>& component)
{
	// find index
	int idx = -1;
	for (size_t i = 0; i < m_items.size(); i++)
	{
		if (m_items[i].get() == component.get()) {
			idx = (int)i;
			break;
		}
	}
	m_items.erase(m_items.begin() + idx);
	m_contentGroup->removeChild(idx);

	onListUpdate();
}

std::shared_ptr<UIComponent> ScrollableList::getItem(size_t index) const
{
	return m_items[index];
}

void ScrollableList::clearItems()
{
	m_contentGroup->clearChildren();
	m_items.clear();

	onListUpdate();
}

int ScrollableList::getItemCount() const
{
	return (int)m_items.size();
}

void ScrollableList::setSelectedIndex(int index)
{
	if (index == -1 || (index >= 0 && index < m_items.size()))
		m_selectedItem = index;
}

int ScrollableList::getSelectedIndex() const
{
	return m_selectedItem;
}

ScrollableList::ScrollableList(UIPosition position)
{
	m_listGroup = std::make_shared<UIClipRegion>();
	m_contentGroup = std::make_shared<UIGroup>();
	m_scrollHandleGroup = std::make_shared<UIGroup>();
	m_scrollHandleBackgroundOutline = std::make_shared<PlainSquare>();
	m_scrollHandleBackgroundOutline->setColor(Color(0xa8a8a8, 1.f));
	m_scrollHandleBackgroundOutline->setRoundness(m_scrollhandleWidth / 2);
	m_scrollHandleBackground = std::make_shared<PlainSquare>();
	m_scrollHandleBackground->setColor(Color(0x2e2e2e, 1.f));
	m_scrollHandleBackground->setRoundness((m_scrollhandleWidth - m_scrollHandleOutline * 2) / 2);
	m_scrollHandle = std::make_shared<PlainSquare>(UIPosition(float2(), float2()));
	m_scrollHandle->setColor(Color(0x424ae3, 1.f));
	m_scrollHandle->setHoverColor(Color(0x5c63e0, 1.f));
	m_scrollHandle->setRoundness((m_scrollhandleWidth - m_scrollHandleOutline * 2) / 2);

	m_hoverBackground = std::make_shared<PlainSquare>(UIPosition(float2(), float2()));
	m_hoverBackground->setColor(Color(0xffffff, 0.2f));
	m_selectionBackground = std::make_shared<PlainSquare>(UIPosition(float2(), float2()));
	m_selectionBackground->setColor(Color(0xffffff, 0.4f));

	setUIPosition(position);

	UINode::addChild(m_listGroup);
	m_listGroup->addChild(m_hoverBackground);
	m_listGroup->addChild(m_selectionBackground);
	m_listGroup->addChild(m_contentGroup);
	m_listGroup->addChild(m_scrollHandleGroup);
	m_scrollHandleGroup->addChild(m_scrollHandleBackgroundOutline);
	m_scrollHandleGroup->addChild(m_scrollHandleBackground);
	m_scrollHandleGroup->addChild(m_scrollHandle);

	refreshUI();
}
