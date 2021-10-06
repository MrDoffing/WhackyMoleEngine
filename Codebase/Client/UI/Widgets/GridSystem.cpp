#include "pch.h"
#include "GridSystem.h"


void GridPosition::createGridSystem()
{
	if (!m_gridSystemMapX.empty() && !m_gridSystemMapY.empty())
	{
		m_gridSystemMapX.clear();
		m_gridSystemMapY.clear();
	}

	// Create the values matched to thier float position
	for (float i = 0.0f; i < m_gridBlockAmount + 1.0f; i++)
	{
		m_gridSystemMapX.insert(std::pair<GRID_X, float>(static_cast<GRID_X>(i), i * this->m_xUnitSize));
		m_gridSystemMapY.insert(std::pair<GRID_Y, float>(static_cast<GRID_Y>(i), i * this->m_yUnitSize));
	}
}

D2D1_RECT_F GridPosition::calculateRelativeGridSize()
{
	float left = m_gridSystemMapX.find(gridPosition.m_leftRelative)->second;
	float right = m_gridSystemMapX.find(gridPosition.m_rightRelative)->second;
	float top = m_gridSystemMapY.find(gridPosition.m_topRelative)->second;
	float bottom = m_gridSystemMapY.find(gridPosition.m_bottomRelative)->second;

	return D2D1::RectF(left, top, right, bottom);
}

D2D1_RECT_F GridPosition::calculatePositionGridSize()
{
	return D2D1_RECT_F();
}

D2D1_RECT_F GridPosition::calculateAbsoluteGridSize()
{
	return D2D1_RECT_F();
}

void GridPosition::onEvent(const Event* e)
{
	EventID id = e->getID();
	// This event should only be sent out whenever a change has been made
	if (DelegateResolutionEvent::getEventID() == id)
	{
		const DelegateResolutionEvent* v = static_cast<const DelegateResolutionEvent*>(e);
		this->m_windowWidth = static_cast<float>(v->clientWidth);
		this->m_windowHeight = static_cast<float>(v->clientHeight);

		// Calculate new unit size
		this->m_screenSize = calculateScreenCategory();
		this->m_xUnitSize = this->m_windowWidth / this->m_gridBlockAmount;
		this->m_yUnitSize = this->m_windowHeight / this->m_gridBlockAmount;

		// Create new gridsystem
		this->createGridSystem();
	}
}

SCREEN_CATEGORY GridPosition::calculateScreenCategory() const
{
	if (this->m_windowWidth < 720.0f)
	{
		return SCREEN_CATEGORY::SMALL;
	}
	else if (this->m_windowWidth > 2560.0f)
	{
		return SCREEN_CATEGORY::LARGE;
	}
	else
	{
		return SCREEN_CATEGORY::MEDIUM;
	}
}

GridPosition::GridPosition(GRID_X left, GRID_X right, GRID_Y top, GRID_Y bottom, GRID_MODE mode)
{
	this->m_windowWidth = static_cast<float>(Graphics::getInstance()->getScreenSize().x);
	this->m_windowHeight = static_cast<float>(Graphics::getInstance()->getScreenSize().y);

	this->m_gridBlockAmount = 21.0f;

	this->m_screenSize = calculateScreenCategory();
	this->m_xUnitSize = this->m_windowWidth / this->m_gridBlockAmount;
	this->m_yUnitSize = this->m_windowHeight / this->m_gridBlockAmount;

	this->createGridSystem();
}

GridPosition::GridPosition(GRID_X left, float right, GRID_Y top, float bottom, GRID_MODE mode)
{
}

GridPosition::GridPosition(float left, float right, float top, float bottom, GRID_MODE mode)
{
}

D2D1_RECT_F GridPosition::getPosition()
{
	return D2D1_RECT_F();
}

float GridPosition::getXUnitSize()
{
	return m_xUnitSize;
}

float GridPosition::getYUnitSize()
{
	return m_yUnitSize;
}
