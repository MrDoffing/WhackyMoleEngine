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
	float left = m_gridSystemMapX.find(this->m_leftRelative)->second;
	float right = m_gridSystemMapX.find(this->m_rightRelative)->second;
	float top = m_gridSystemMapY.find(this->m_topRelative)->second;
	float bottom = m_gridSystemMapY.find(this->m_bottomRelative)->second;

	return D2D1::RectF(left, top, right, bottom);
}

D2D1_RECT_F GridPosition::calculatePositionGridSize()
{
	float left = 0.0f;
	float top = 0.0f;
	float right = 0.0f;
	float bottom = 0.0f;
	if (this->m_position == GRID_POSITION_TYPE::TOP_LEFT) 
	{
		left = m_gridSystemMapX.find(this->m_leftRelative)->second;
		top = m_gridSystemMapY.find(this->m_topRelative)->second;
		right = left + this->m_rightAbsolute;
		bottom = top + this->m_bottomAbsolute;
	}
	else if(this->m_position == GRID_POSITION_TYPE::TOP_RIGHT)
	{
		right = m_gridSystemMapX.find(this->m_rightRelative)->second;
		top = m_gridSystemMapY.find(this->m_topRelative)->second;
		left = right - this->m_leftAbsolute;
		bottom = top + this->m_bottomAbsolute;
	}
	else if (this->m_position == GRID_POSITION_TYPE::BOTTOM_LEFT)
	{
		left = m_gridSystemMapX.find(this->m_leftRelative)->second;
		bottom = m_gridSystemMapY.find(this->m_bottomRelative)->second;
		right = left + this->m_rightAbsolute;
		top = bottom - this->m_topAbsolute;
	}
	else if (this->m_position == GRID_POSITION_TYPE::BOTTOM_RIGHT) 
	{
		right = m_gridSystemMapX.find(this->m_rightRelative)->second;
		bottom = m_gridSystemMapY.find(this->m_bottomRelative)->second;
		left = right - this->m_leftAbsolute;
		top = bottom - this->m_topAbsolute;
	}

	return D2D1::RectF(left, top, right, bottom);
}

D2D1_RECT_F GridPosition::calculateAbsoluteGridSize()
{
	return D2D1::RectF(this->m_leftAbsolute, this->m_topAbsolute, this->m_rightAbsolute, this->m_bottomAbsolute);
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

// widget will scale with the screen.
GridPosition::GridPosition(GRID_X left, GRID_X right, GRID_Y top, GRID_Y bottom)
{
	EventListener::attach<DelegateResolutionEvent>();

	//Define everything related to the grid system
	this->m_gridMode = GRID_MODE::RELATIVE_GRID;
	this->m_gridBlockAmount = BLOCK_AMOUNT;
	this->m_position = GRID_POSITION_TYPE::NONE;

	this->m_windowWidth = static_cast<float>(Graphics::getInstance()->getScreenSize().x);
	this->m_windowHeight = static_cast<float>(Graphics::getInstance()->getScreenSize().y);
	this->m_xUnitSize = this->m_windowWidth / this->m_gridBlockAmount;
	this->m_yUnitSize = this->m_windowHeight / this->m_gridBlockAmount;
	this->m_screenSize = calculateScreenCategory();

	// Save and set provided variables
	this->m_leftRelative = left;
	this->m_rightRelative = right;
	this->m_topRelative = top;
	this->m_bottomRelative = bottom;

	this->m_leftAbsolute = 0.0f;
	this->m_rightAbsolute = 0.0f;
	this->m_topAbsolute = 0.0f;
	this->m_bottomAbsolute = 0.0f;

	// Create grid system
	this->createGridSystem();
}

// widget has a position that will readjust with the screen, but the widget size is in pixels.
GridPosition::GridPosition(GRID_X left, float right, GRID_Y top, float bottom)
{
	EventListener::attach<DelegateResolutionEvent>();

	//Define everything related to the grid system
	this->m_gridMode = GRID_MODE::POSITION_GRID;
	this->m_gridBlockAmount = BLOCK_AMOUNT;
	this->m_position = GRID_POSITION_TYPE::TOP_LEFT;

	this->m_windowWidth = static_cast<float>(Graphics::getInstance()->getScreenSize().x);
	this->m_windowHeight = static_cast<float>(Graphics::getInstance()->getScreenSize().y);
	this->m_xUnitSize = this->m_windowWidth / this->m_gridBlockAmount;
	this->m_yUnitSize = this->m_windowHeight / this->m_gridBlockAmount;
	this->m_screenSize = calculateScreenCategory();

	// Save and set provided variables
	this->m_leftRelative = left;
	this->m_rightRelative = GRID_X::XNONE;
	this->m_topRelative = top;
	this->m_bottomRelative = GRID_Y::YNONE;

	this->m_leftAbsolute = 0.0f;
	this->m_rightAbsolute = right;
	this->m_topAbsolute = 0.0f;
	this->m_bottomAbsolute = bottom;

	// Create grid system
	this->createGridSystem();
}

GridPosition::GridPosition(float left, GRID_X right, GRID_Y top, float bottom)
{
	EventListener::attach<DelegateResolutionEvent>();

	//Define everything related to the grid system
	this->m_gridMode = GRID_MODE::POSITION_GRID;
	this->m_gridBlockAmount = BLOCK_AMOUNT;
	this->m_position = GRID_POSITION_TYPE::TOP_RIGHT;

	this->m_windowWidth = static_cast<float>(Graphics::getInstance()->getScreenSize().x);
	this->m_windowHeight = static_cast<float>(Graphics::getInstance()->getScreenSize().y);
	this->m_xUnitSize = this->m_windowWidth / this->m_gridBlockAmount;
	this->m_yUnitSize = this->m_windowHeight / this->m_gridBlockAmount;
	this->m_screenSize = calculateScreenCategory();

	// Save and set provided variables
	this->m_leftRelative = GRID_X::XNONE;
	this->m_rightRelative = right;
	this->m_topRelative = top;
	this->m_bottomRelative = GRID_Y::YNONE;

	this->m_leftAbsolute = left;
	this->m_rightAbsolute = 0.0f;
	this->m_topAbsolute = 0.0f;
	this->m_bottomAbsolute = bottom;

	// Create grid system
	this->createGridSystem();
}

GridPosition::GridPosition(GRID_X left, float right, float top, GRID_Y bottom)
{
	EventListener::attach<DelegateResolutionEvent>();

	//Define everything related to the grid system
	this->m_gridMode = GRID_MODE::POSITION_GRID;
	this->m_gridBlockAmount = BLOCK_AMOUNT;
	this->m_position = GRID_POSITION_TYPE::BOTTOM_LEFT;

	this->m_windowWidth = static_cast<float>(Graphics::getInstance()->getScreenSize().x);
	this->m_windowHeight = static_cast<float>(Graphics::getInstance()->getScreenSize().y);
	this->m_xUnitSize = this->m_windowWidth / this->m_gridBlockAmount;
	this->m_yUnitSize = this->m_windowHeight / this->m_gridBlockAmount;
	this->m_screenSize = calculateScreenCategory();

	// Save and set provided variables
	this->m_leftRelative = left;
	this->m_rightRelative = GRID_X::XNONE;
	this->m_topRelative = GRID_Y::YNONE;
	this->m_bottomRelative = bottom;

	this->m_leftAbsolute = 0.0f;
	this->m_rightAbsolute = right;
	this->m_topAbsolute = top;
	this->m_bottomAbsolute = 0.0f;

	// Create grid system
	this->createGridSystem();
}

GridPosition::GridPosition(float left, GRID_X right, float top, GRID_Y bottom)
{
	EventListener::attach<DelegateResolutionEvent>();

	//Define everything related to the grid system
	this->m_gridMode = GRID_MODE::POSITION_GRID;
	this->m_gridBlockAmount = BLOCK_AMOUNT;
	this->m_position = GRID_POSITION_TYPE::BOTTOM_RIGHT;

	this->m_windowWidth = static_cast<float>(Graphics::getInstance()->getScreenSize().x);
	this->m_windowHeight = static_cast<float>(Graphics::getInstance()->getScreenSize().y);
	this->m_xUnitSize = this->m_windowWidth / this->m_gridBlockAmount;
	this->m_yUnitSize = this->m_windowHeight / this->m_gridBlockAmount;
	this->m_screenSize = calculateScreenCategory();

	// Save and set provided variables
	this->m_leftRelative = GRID_X::XNONE;
	this->m_rightRelative = right;
	this->m_topRelative = GRID_Y::YNONE;
	this->m_bottomRelative = bottom;

	this->m_leftAbsolute = left;
	this->m_rightAbsolute = 0.0f;
	this->m_topAbsolute = top;
	this->m_bottomAbsolute = 0.0f;

	// Create grid system
	this->createGridSystem();
}

// widget has a locked position in pixels, and does not consider the screen size.
GridPosition::GridPosition(float left, float right, float top, float bottom)
{
	EventListener::attach<DelegateResolutionEvent>();

	//Define everything related to the grid system
	this->m_gridMode = GRID_MODE::ABSOLUTE_GRID;
	this->m_gridBlockAmount = BLOCK_AMOUNT;

	this->m_windowWidth = static_cast<float>(Graphics::getInstance()->getScreenSize().x);
	this->m_windowHeight = static_cast<float>(Graphics::getInstance()->getScreenSize().y);
	this->m_xUnitSize = this->m_windowWidth / this->m_gridBlockAmount;
	this->m_yUnitSize = this->m_windowHeight / this->m_gridBlockAmount;
	this->m_screenSize = calculateScreenCategory();

	// Save and set provided variables
	this->m_leftRelative = GRID_X::XNONE;
	this->m_rightRelative = GRID_X::XNONE;
	this->m_topRelative = GRID_Y::YNONE;
	this->m_bottomRelative = GRID_Y::YNONE;

	this->m_leftAbsolute = left;
	this->m_rightAbsolute = right;
	this->m_topAbsolute = top;
	this->m_bottomAbsolute = bottom;

	// Create grid system
	this->createGridSystem();
}

// Function used to fetch the position of an object
D2D1_RECT_F GridPosition::getPosition()
{
	if (this->m_gridMode == GRID_MODE::POSITION_GRID)
	{
		return calculatePositionGridSize();
	}
	else if (this->m_gridMode == GRID_MODE::RELATIVE_GRID)
	{
		return calculateRelativeGridSize();
	}
	else 
	{
		return calculateAbsoluteGridSize();
	}
}

float GridPosition::getXUnitSize()
{
	return m_xUnitSize;
}

float GridPosition::getYUnitSize()
{
	return m_yUnitSize;
}
