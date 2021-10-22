#include "pch.h"
#include "GridSystem.h"


//
//
//void GridPosition::createGridSystem()
//{
//	if (!m_gridSystemMapX.empty() && !m_gridSystemMapY.empty())
//	{
//		m_gridSystemMapX.clear();
//		m_gridSystemMapY.clear();
//	}
//
//	// Create the values matched to thier float position
//	for (float i = 0.0f; i < m_gridBlockAmount + 1.0f; i++)
//	{
//		m_gridSystemMapX.insert(std::pair<GRID_X, float>(static_cast<GRID_X>(i), i * this->m_xUnitSize));
//		m_gridSystemMapY.insert(std::pair<GRID_Y, float>(static_cast<GRID_Y>(i), i * this->m_yUnitSize));
//	}
//
//	//if (this->m_positionType == GRID_POSITION_TYPE::TOP_LEFT)
//	//{
//
//	//}
//	//else if (this->m_positionType == GRID_POSITION_TYPE::TOP_RIGHT)
//	//{
//
//	//}
//	//else if (this->m_positionType == GRID_POSITION_TYPE::BOTTOM_LEFT)
//	//{
//
//	//}
//	//else if (this->m_positionType == GRID_POSITION_TYPE::BOTTOM_RIGHT)
//	//{
//
//	//}
//	//else if (this->m_positionType == GRID_POSITION_TYPE::TOP)
//	//{
//
//	//}
//	//else if (this->m_positionType == GRID_POSITION_TYPE::BOTTOM)
//	//{
//
//	//}
//	//else if (this->m_positionType == GRID_POSITION_TYPE::CENTER)
//	//{
//
//	//}
//}
//
//D2D1_RECT_F GridPosition::calculateRelativeGridSize()
//{
//	this->m_absolutePosition.m_left = m_gridSystemMapX.find(this->m_relativePosition.m_left)->second;
//	this->m_absolutePosition.m_right = m_gridSystemMapX.find(this->m_relativePosition.m_right)->second;
//	this->m_absolutePosition.m_top = m_gridSystemMapY.find(this->m_relativePosition.m_top)->second;
//	this->m_absolutePosition.m_bottom = m_gridSystemMapY.find(this->m_relativePosition.m_bottom)->second;
//
//	this->m_absolutePosition.m_width = this->m_absolutePosition.m_right - this->m_absolutePosition.m_left;
//	this->m_absolutePosition.m_height = this->m_absolutePosition.m_bottom - this->m_absolutePosition.m_top;
//
//	return D2D1::RectF(this->m_absolutePosition.m_left, this->m_absolutePosition.m_top, this->m_absolutePosition.m_right, this->m_absolutePosition.m_bottom);
//}
//
//D2D1_RECT_F GridPosition::calculatePositionGridSize()
//{
//	if (this->m_positionType == GRID_POSITION_TYPE::TOP_LEFT) 
//	{
//		this->m_absolutePosition.m_left = m_gridSystemMapX.find(this->m_relativePosition.m_left)->second;
//		this->m_absolutePosition.m_top = m_gridSystemMapY.find(this->m_relativePosition.m_top)->second;
//		this->m_absolutePosition.m_right = this->m_absolutePosition.m_left + this->m_absolutePosition.m_width;
//		this->m_absolutePosition.m_bottom = this->m_absolutePosition.m_top + this->m_absolutePosition.m_height;
//	}
//	else if(this->m_positionType == GRID_POSITION_TYPE::TOP_RIGHT)
//	{
//		this->m_absolutePosition.m_right = m_gridSystemMapX.find(this->m_relativePosition.m_right)->second;
//		this->m_absolutePosition.m_top = m_gridSystemMapY.find(this->m_relativePosition.m_top)->second;
//		this->m_absolutePosition.m_left = this->m_absolutePosition.m_right - this->m_absolutePosition.m_width;
//		this->m_absolutePosition.m_bottom = this->m_absolutePosition.m_top + this->m_absolutePosition.m_height;
//	}
//	else if (this->m_positionType == GRID_POSITION_TYPE::BOTTOM_LEFT)
//	{
//		this->m_absolutePosition.m_left = m_gridSystemMapX.find(this->m_relativePosition.m_left)->second;
//		this->m_absolutePosition.m_bottom = m_gridSystemMapY.find(this->m_relativePosition.m_bottom)->second;
//		this->m_absolutePosition.m_right = this->m_absolutePosition.m_left + this->m_absolutePosition.m_width;
//		this->m_absolutePosition.m_top = this->m_absolutePosition.m_bottom - this->m_absolutePosition.m_height;
//	}
//	else if (this->m_positionType == GRID_POSITION_TYPE::BOTTOM_RIGHT) 
//	{
//		this->m_absolutePosition.m_right = m_gridSystemMapX.find(this->m_relativePosition.m_right)->second;
//		this->m_absolutePosition.m_bottom = m_gridSystemMapY.find(this->m_relativePosition.m_bottom)->second;
//		this->m_absolutePosition.m_left = this->m_absolutePosition.m_right - this->m_absolutePosition.m_width;
//		this->m_absolutePosition.m_top = this->m_absolutePosition.m_bottom - this->m_absolutePosition.m_height;
//	}
//	else if (this->m_positionType == GRID_POSITION_TYPE::TOP)
//	{
//		this->m_absolutePosition.m_top = m_gridSystemMapY.find(this->m_relativePosition.m_top)->second;
//		this->m_absolutePosition.m_bottom = this->m_absolutePosition.m_top + this->m_absolutePosition.m_height;
//		this->m_absolutePosition.m_right = m_gridSystemMapX.find(this->m_relativePosition.m_right)->second + this->m_absolutePosition.m_width * 0.5f;
//		this->m_absolutePosition.m_left = m_gridSystemMapX.find(this->m_relativePosition.m_left)->second - this->m_absolutePosition.m_width * 0.5f;
//	}
//	else if (this->m_positionType == GRID_POSITION_TYPE::BOTTOM)
//	{
//		this->m_absolutePosition.m_bottom = m_gridSystemMapY.find(this->m_relativePosition.m_bottom)->second;
//		this->m_absolutePosition.m_top = this->m_absolutePosition.m_bottom - this->m_absolutePosition.m_height;
//		this->m_absolutePosition.m_right = m_gridSystemMapX.find(this->m_relativePosition.m_right)->second + this->m_absolutePosition.m_width * 0.5f;
//		this->m_absolutePosition.m_left = m_gridSystemMapX.find(this->m_relativePosition.m_left)->second - this->m_absolutePosition.m_width * 0.5f;
//	}
//	else if (this->m_positionType == GRID_POSITION_TYPE::CENTER)
//	{
//		this->m_absolutePosition.m_left = m_gridSystemMapX.find(this->m_relativePosition.m_left)->second + this->m_absolutePosition.m_width * 0.5f;
//		this->m_absolutePosition.m_right = m_gridSystemMapX.find(this->m_relativePosition.m_right)->second - this->m_absolutePosition.m_width * 0.5f;
//		this->m_absolutePosition.m_top = m_gridSystemMapY.find(this->m_relativePosition.m_top)->second - this->m_absolutePosition.m_height * 0.5f;
//		this->m_absolutePosition.m_bottom = m_gridSystemMapY.find(this->m_relativePosition.m_bottom)->second + this->m_absolutePosition.m_height * 0.5f;
//	}
//
//	this->m_absolutePosition.m_width = calculateWidth();
//	this->m_absolutePosition.m_height = calculateHeight();
//
//	return D2D1::RectF(this->m_absolutePosition.m_left, this->m_absolutePosition.m_top, this->m_absolutePosition.m_right, this->m_absolutePosition.m_bottom);
//}
//
//D2D1_RECT_F GridPosition::calculateAbsoluteGridSize()
//{
//	this->m_originalSize.m_width = this->m_originalSize.m_right - this->m_originalSize.m_left;
//	this->m_originalSize.m_height = this->m_originalSize.m_bottom - this->m_originalSize.m_top;
//
//	this->m_absolutePosition.m_width = this->m_absolutePosition.m_right - this->m_absolutePosition.m_left;
//	this->m_absolutePosition.m_height = this->m_absolutePosition.m_bottom - this->m_absolutePosition.m_top;
//
//	return D2D1::RectF(this->m_absolutePosition.m_left, this->m_absolutePosition.m_top, this->m_absolutePosition.m_right, this->m_absolutePosition.m_bottom);


//
//void GridPosition::changeAbsolutePosition(float left, float right, float top, float bottom)
//{
//	this->m_absolutePosition.m_left = left;
//	this->m_absolutePosition.m_right = right;
//	this->m_absolutePosition.m_top = top;
//	this->m_absolutePosition.m_bottom = bottom;
//	this->m_absolutePosition.m_width = calculateWidth();
//	this->m_absolutePosition.m_height = calculateHeight();
//}

bool GridPosition::checkIfPercentageChange() const
{
	if (this->m_positionType == GRID_POSITION_TYPE::CENTER || 
		this->m_positionType == GRID_POSITION_TYPE::TOP || 
		this->m_positionType == GRID_POSITION_TYPE::BOTTOM ||
		this->m_positionType == GRID_POSITION_TYPE::NONE)
	{
		return true;
	}
	return false;
}

bool GridPosition::checkIfLeftSideShouldScale() const
{
	if (this->m_positionType == GRID_POSITION_TYPE::TOP_RIGHT || 
		this->m_positionType == GRID_POSITION_TYPE::BOTTOM_RIGHT || 
		this->m_positionType == GRID_POSITION_TYPE::TOP ||
		this->m_positionType == GRID_POSITION_TYPE::BOTTOM ||
		this->m_positionType == GRID_POSITION_TYPE::CENTER ||
		this->m_positionType == GRID_POSITION_TYPE::NONE)
	{
		return true;
	}
	return false;
}

bool GridPosition::checkIfRightSideShouldScale() const
{
	if (this->m_positionType == GRID_POSITION_TYPE::TOP_LEFT || 
		this->m_positionType == GRID_POSITION_TYPE::BOTTOM_LEFT || 
		this->m_positionType == GRID_POSITION_TYPE::TOP ||
		this->m_positionType == GRID_POSITION_TYPE::BOTTOM ||
		this->m_positionType == GRID_POSITION_TYPE::CENTER ||
		this->m_positionType == GRID_POSITION_TYPE::NONE)
	{
		return true;
	}
	return false;
}

bool GridPosition::checkIfTopSideShouldScale() const
{
	if (this->m_positionType == GRID_POSITION_TYPE::BOTTOM_RIGHT || 
		this->m_positionType == GRID_POSITION_TYPE::BOTTOM_LEFT || 
		this->m_positionType == GRID_POSITION_TYPE::CENTER ||
		this->m_positionType == GRID_POSITION_TYPE::NONE)
	{
		return true;
	}
	return false;
}

bool GridPosition::checkIfBottomSideShouldScale() const
{
	if (this->m_positionType == GRID_POSITION_TYPE::TOP_LEFT || 
		this->m_positionType == GRID_POSITION_TYPE::TOP_RIGHT || 
		this->m_positionType == GRID_POSITION_TYPE::CENTER ||
		this->m_positionType == GRID_POSITION_TYPE::NONE)
	{
		return true;
	}
	return false;
}

float GridPosition::calculateWidth(AbsolutePosition position)
{
	float width = position.m_right - position.m_left;
	if (width < 0)
	{
		width = width * (-1.0f);
	}
	return width;
}

float GridPosition::calculateHeight(AbsolutePosition position)
{
	float height = position.m_bottom - position.m_top;
	if (height < 0)
	{
		height = height * (-1.0f);
	}
	return height;
}

GridPosition::GridPosition(GRID_X x, GRID_Y y, float width, float height, GRID_POSITION_TYPE positionType)
{
	if (x == GRID_X::XNONE || y == GRID_Y::YNONE || positionType == GRID_POSITION_TYPE::NONE)
	{
		//We do not want to readjust this thing the normal way
	}
	// Save and set provided variables
	this->m_relativePosition.m_x = x;
	this->m_relativePosition.m_y = y;

	// Create grid system based on the position type
	this->m_positionType = positionType;
	this->m_gridSystem = GridSystem(this->m_positionType);

	// Fetch position data
	this->m_originalPosition = this->m_gridSystem.getPosition(this->m_relativePosition, this->m_positionType);
	this->m_absolutePosition = this->m_originalPosition;
}

// Because we do not want widgets to scale outside of screen, we scale them based on what position type they have.
void GridPosition::scaleWidget(float percentage)
{
	AbsolutePosition newPosition = this->m_absolutePosition;
	float multiplier = percentage;
	float secondMultiplier = percentage;

	//Depending on what type we might need to readjust the scale to make sure it does not scale twice as big as other widgets
	if (this->checkIfPercentageChange())
	{
		multiplier = percentage * 0.5f;
	}

	// Once we have the multiplier we can scale the widget based on it position type
	if(this->checkIfRightSideShouldScale())
	{
		newPosition.m_right = m_absolutePosition.m_left + this->m_originalPosition.m_width * multiplier;
	}

	if (this->checkIfBottomSideShouldScale())
	{
		newPosition.m_bottom = m_absolutePosition.m_top + this->m_originalPosition.m_height * multiplier;
	}

	if (this->checkIfLeftSideShouldScale())
	{
		newPosition.m_left = m_absolutePosition.m_right - this->m_originalPosition.m_width * multiplier;
	}

	if(this->checkIfTopSideShouldScale())
	{
		newPosition.m_top = m_absolutePosition.m_bottom - this->m_originalPosition.m_width * multiplier;
	}

	// Special case scaling as they need the original percentage for these
	if (this->m_positionType == GRID_POSITION_TYPE::TOP) 
	{
		newPosition.m_bottom = m_absolutePosition.m_top + this->m_originalPosition.m_height * percentage;
	}

	if (this->m_positionType == GRID_POSITION_TYPE::BOTTOM)
	{
		newPosition.m_top = m_absolutePosition.m_bottom - this->m_originalPosition.m_width * percentage;
	}

	// Calculate the new size of it and set it as the current position
	newPosition.m_width = calculateWidth(newPosition);
	newPosition.m_height = calculateHeight(newPosition);
	this->m_absolutePosition = newPosition;
}

AbsolutePosition GridPosition::getAbsolutePosition()
{
	return this->m_absolutePosition;
}

RelativePosition GridPosition::getRelativePosition()
{
	return this->m_relativePosition;
}

GRID_POSITION_TYPE GridPosition::getGridPositionType()
{
	return this->m_positionType;
}

D2D1_RECT_F GridPosition::getPosition()
{
	return D2D1::Rect(
		m_absolutePosition.m_left,
		m_absolutePosition.m_top,
		m_absolutePosition.m_right,
		m_absolutePosition.m_bottom
	);
}

void GridPosition::changeGridPositionType(GRID_POSITION_TYPE positionType)
{
	this->m_positionType = positionType;
}

void GridSystem::onEvent(const Event* e)
{
	EventID id = e->getID();
	// This event should only be sent out whenever a change has been made
	if (DelegateResolutionEvent::getEventID() == id)
	{
		const DelegateResolutionEvent* v = static_cast<const DelegateResolutionEvent*>(e);
		this->m_windowWidth = static_cast<float>(v->clientWidth);
		this->m_windowHeight = static_cast<float>(v->clientHeight);
		this->m_screenSize = calculateScreenCategory();
		this->m_origo = calculateOrigo();
	}
}

float GridSystem::calculateYPosition(GRID_Y y) const
{
	return 0.0f;
}

float GridSystem::calculateXPosition(GRID_X x) const
{
	return 0.0f;
}

float GridSystem::calculateGridBlockSize() const
{
	return this->m_gridSize / BLOCK_AMOUNT;
}

D2D1_POINT_2F GridSystem::calculateOrigo() const
{
	if (this->m_gridSystemType == GRID_POSITION_TYPE::TOP_LEFT || this->m_gridSystemType == GRID_POSITION_TYPE::NONE)
		return D2D1::Point2F(0.0f, 0.0f);
	
	if (this->m_gridSystemType == GRID_POSITION_TYPE::TOP_RIGHT)
		return D2D1::Point2F(this->m_windowHeight, 0.0f);
	
	if (this->m_gridSystemType == GRID_POSITION_TYPE::BOTTOM_LEFT)
		return D2D1::Point2F(0.0f, this->m_windowWidth);
	
	if (this->m_gridSystemType == GRID_POSITION_TYPE::BOTTOM_RIGHT)
		return D2D1::Point2F(this->m_windowHeight, this->m_windowWidth);
	
	if (this->m_gridSystemType == GRID_POSITION_TYPE::CENTER)
		return D2D1::Point2F((this->m_windowHeight * 0.5f) - (this->m_gridSize * 0.5f), (this->m_windowWidth * 0.5f) - (this->m_gridSize * 0.5f));
	
	if (this->m_gridSystemType == GRID_POSITION_TYPE::TOP)
		return D2D1::Point2F((this->m_windowHeight * 0.5f) - (this->m_gridSize * 0.5f), 0.0f);
	
	if (this->m_gridSystemType == GRID_POSITION_TYPE::BOTTOM)
		return D2D1::Point2F(0.0f, (this->m_windowWidth * 0.5f) - (this->m_gridSize * 0.5f));
}

SCREEN_CATEGORY GridSystem::calculateScreenCategory() const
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

GridSystem::GridSystem(GRID_POSITION_TYPE positionType)
{
	this->m_gridSystemType = positionType;
	this->m_windowWidth = static_cast<float>(Graphics::getInstance()->getScreenSize().x);
	this->m_windowHeight = static_cast<float>(Graphics::getInstance()->getScreenSize().y);
	this->m_screenSize = calculateScreenCategory();
	this->m_origo = calculateOrigo();

	this->m_gridSize = 500.0f;
	this->m_gridBlockSize = this->calculateGridBlockSize();
}

void GridSystem::changeGridSystemType(GRID_POSITION_TYPE gridSystemType)
{
	this->m_gridSystemType = gridSystemType;
}

AbsolutePosition GridSystem::getPosition(RelativePosition position, float width, float height)
{
	AbsolutePosition newPosition;
	float x = this->calculateXPosition(position.m_x);
	float y = this->calculateYPosition(position.m_y);

	switch (this->m_gridSystemType)
	{
	case GRID_POSITION_TYPE::TOP_LEFT:
		newPosition.m_left = x;
		newPosition.m_top = y;
		newPosition.m_right = newPosition.m_left + width;
		newPosition.m_bottom = newPosition.m_top + height;
		break;
	case GRID_POSITION_TYPE::TOP_RIGHT:
		newPosition.m_right = x;
		newPosition.m_top = y;
		newPosition.m_left = newPosition.m_right - width;
		newPosition.m_bottom = newPosition.m_top + height;
		break;
	case GRID_POSITION_TYPE::BOTTOM_LEFT:
		newPosition.m_left = x;
		newPosition.m_bottom = y;
		newPosition.m_right = newPosition.m_left + width;
		newPosition.m_top = newPosition.m_bottom - height;
		break;
	case GRID_POSITION_TYPE::BOTTOM_RIGHT:
		newPosition.m_right = x;
		newPosition.m_bottom = y;
		newPosition.m_left = newPosition.m_right - width;
		newPosition.m_top = newPosition.m_bottom - height;
		break;
	case GRID_POSITION_TYPE::CENTER:
		newPosition.m_top = y - (height * 0.5f);
		newPosition.m_bottom = y + (height * 0.5f);
		newPosition.m_left = x - (width * 0.5f);
		newPosition.m_right = x + (width * 0.5f);
		break;
	case GRID_POSITION_TYPE::TOP:
		newPosition.m_top = y;
		newPosition.m_bottom = newPosition.m_top + height;
		newPosition.m_left = x - (width * 0.5f);
		newPosition.m_right = x + (width * 0.5f);
		break;
	case GRID_POSITION_TYPE::BOTTOM:
		newPosition.m_bottom = y;
		newPosition.m_top = newPosition.m_bottom - height;
		newPosition.m_left = x - (width * 0.5f);
		newPosition.m_right = x + (width * 0.5f);
		break;
	case GRID_POSITION_TYPE::NONE:
		break;
	default:
		break;
	}
	return newPosition;
}
