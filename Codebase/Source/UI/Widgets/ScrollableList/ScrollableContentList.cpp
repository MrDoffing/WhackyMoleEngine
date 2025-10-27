#include "pch.h"
#include "ScrollableContentList.h"

void ScrollableContentList::refreshUI()
{
	D2D1_RECT_F rect = m_UIPosition.getRect();

	m_listSize = float2(rect.right - rect.left, rect.bottom - rect.top);

	m_listGroup->setUIPosition(UIPosition(rect));
	m_scrollHandleGroup->setTranslation(rect.right + m_scrollHandleEdgeOffset, (rect.top + rect.bottom) / 2);
	m_scrollHandleSize = float2(m_scrollHandleWidth, m_listSize.y - 20);
	m_scrollBackgroundSize = float2(m_scrollBackgroundWidth, m_listSize.y - 20);
	m_scrollHandleBackground->setUIPosition(UIPosition(float2(), m_scrollBackgroundSize, HorAlign::Center, VerAlign::Center));
}

void ScrollableContentList::draw(const D2D1::Matrix3x2F& transform)
{
	// DEBUG code (shows clip region)
	//this->setBrush(0x4DA24A, 0.5f);
	//Graphics2D::FillRectangle(m_UIPosition.getRect(), m_brush.Get());
}

bool ScrollableContentList::checkMouseHover()
{
	if (!isVisible())
		return false;
	D2D1_RECT_F rect = m_UIPosition.getRect();
	float2 relativeMP = UIComponent::getRelativeMousePosition();
	return relativeMP.x > rect.left
		&& relativeMP.x < rect.right
		&& relativeMP.y > rect.top
		&& relativeMP.y < rect.bottom
		&& IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE;
}

D2D1_RECT_F ScrollableContentList::getItemContentRect()
{
	D2D1_RECT_F maxRect{};
	for (size_t i = 0; i < m_items.size(); i++) {
		std::shared_ptr<UIComponent> item = m_items[i];
		D2D1_RECT_F itemRect = item->getUIPosition().getRect();
		if (i == 0) {
			maxRect = itemRect;
		}
		else {
			maxRect.left = min(maxRect.left, itemRect.left);
			maxRect.top = min(maxRect.top, itemRect.top);
			maxRect.right = max(maxRect.right, itemRect.right);
			maxRect.bottom = max(maxRect.bottom, itemRect.bottom);
		}
	}
	return maxRect;
}

void ScrollableContentList::onListUpdate()
{
	// update scroll widget
	float scrollHandleFactor = Saturate(m_listSize.y / m_contentHeight);
	m_scrollHandleShadow->setUIPosition(UIPosition(float2(), float2(m_scrollHandleSize.x, m_scrollHandleSize.y * scrollHandleFactor), HorAlign::Center, VerAlign::Top));
	const float shadowOffset = 3.f;
	m_scrollHandleFront->setUIPosition(UIPosition(float2(0.f, -shadowOffset), float2(m_scrollHandleSize.x, m_scrollHandleSize.y * scrollHandleFactor - shadowOffset), HorAlign::Center, VerAlign::Top));
}

void ScrollableContentList::setContentHeight(float height)
{
	m_contentHeight = height;
}

float ScrollableContentList::getContentHeight() const
{
	return m_contentHeight;
}

void ScrollableContentList::updateInteraction(float dt)
{
	bool isHoveringList = checkMouseHover();
	bool updateScrollHandle =
		(m_contentHeight > m_listSize.y) && // if content greater than list capacity
		(m_contentHeight > 0) && // if content size non zero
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
		if (m_scrollHandleShadow->checkMouseIntersection() && IO::mousePressed(IO::LEFT)) {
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
			m_scrollOffset = m_mouseClickScrollOffset + mouseYScrollFactor * m_contentHeight;

			if (IO::mouseReleased(IO::LEFT)) {
				m_scrollHandlePressed = false;
			}
		}

		// limit scroll offset
		float allowedScroll = min(m_listSize.y - m_contentHeight, 0);
		m_scrollOffset = Clamp<float>(m_scrollOffset, allowedScroll, 0.f);

		// Animate desired scroll
		m_scrollActualOffset = SmoothInterpolate(m_scrollActualOffset, m_scrollOffset, 5.f, dt);

		// update scroll handle position
		float scrollbarFactor = Clamp(-m_scrollActualOffset / m_contentHeight, 0.f, 1.f);
		m_scrollHandleShadow->setTranslation(0, m_scrollHandleSize.y * Map(scrollbarFactor, 0, 1, -0.5f, 0.5f));
	}

	// update item position
	m_contentGroup->setTranslation(0.f, m_scrollActualOffset);
}

void ScrollableContentList::addItem(const std::shared_ptr<UIComponent>& component)
{
	m_contentGroup->addChild(component);
	m_items.push_back(component);

	onListUpdate();
}

void ScrollableContentList::removeItem(const std::shared_ptr<UIComponent>& component)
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

std::shared_ptr<UIComponent> ScrollableContentList::getItem(size_t index) const
{
	return m_items[index];
}

void ScrollableContentList::clearItems()
{
	m_contentGroup->clearChildren();
	m_items.clear();

	onListUpdate();
}

ScrollableContentList::ScrollableContentList(UIPosition position)
{
	m_listGroup = std::make_shared<UIClipRegion>();
	m_contentGroup = std::make_shared<UIGroup>();
	m_scrollHandleGroup = std::make_shared<UIGroup>();
	m_scrollHandleBackground = std::make_shared<UIRectangle>();
	m_scrollHandleBackground->setSolidFillColor(Color(0x2b212a, 1.f));
	m_scrollHandleBackground->setSolidOutline(Color(0x3e3546, 1.f), m_scrollBackgroundOutline);
	m_scrollHandleBackground->setRoundness(m_scrollBackgroundWidth / 6);
	m_scrollHandleShadow = std::make_shared<UIRectangle>(UIPosition(float2(), float2()));
	m_scrollHandleShadow->setSolidFillColor(Color(0x3e3546, 1.f));
	m_scrollHandleShadow->setRoundness(m_scrollHandleWidth / 4);
	m_scrollHandleFront = std::make_shared<UIRectangle>(UIPosition(float2(), float2()));
	m_scrollHandleFront->setSolidFillColor(Color(0x7f708a, 1.f));
	m_scrollHandleFront->setRoundness(m_scrollHandleWidth / 4);
	m_scrollHandleShadow->addChild(m_scrollHandleFront);

	setUIPosition(position);

	UINode::addChild(m_listGroup);
	UINode::addChild(m_scrollHandleGroup);
	m_listGroup->addChild(m_contentGroup);
	m_scrollHandleGroup->addChild(m_scrollHandleBackground);
	m_scrollHandleGroup->addChild(m_scrollHandleShadow);
}
