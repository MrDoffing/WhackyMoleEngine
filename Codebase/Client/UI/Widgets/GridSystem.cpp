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

//DONE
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

//DONE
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

//DONE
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

//DONE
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

//DONE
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

//DONE
float GridPosition::calculateWidth(AbsolutePosition position)
{
	float width = position.m_right - position.m_left;
	if (width < 0)
	{
		width = width * (-1.0f);
	}
	return width;
}

//DONE
float GridPosition::calculateHeight(AbsolutePosition position)
{
	float height = position.m_bottom - position.m_top;
	if (height < 0)
	{
		height = height * (-1.0f);
	}
	return height;
}

//DONE
void GridPosition::onEvent(const Event* e)
{
	EventID id = e->getID();
	// This event should only be sent out whenever a change has been made
	if (DelegateResolutionEvent::getEventID() == id)
	{
		if (this->m_willAdjust) 
		{
			const DelegateResolutionEvent* v = static_cast<const DelegateResolutionEvent*>(e);
			this->m_gridSystem.updateGridSystem(static_cast<float>(v->clientWidth), static_cast<float>(v->clientHeight));

			this->m_originalPosition = this->m_gridSystem.getPosition(this->m_relativePosition, this->m_originalPosition.m_width, this->m_originalPosition.m_height);
			this->m_currentPosition = this->m_gridSystem.getPosition(this->m_relativePosition, this->m_currentPosition.m_width, this->m_currentPosition.m_height);
		}
	}
}

//DONE
GridPosition::GridPosition(GRID_X x, GRID_Y y, float width, float height, GRID_POSITION_TYPE positionType)
{
	// will the object readjust to the screen size
	this->m_willAdjust = true;
	if (x == GRID_X::XNONE || y == GRID_Y::YNONE || positionType == GRID_POSITION_TYPE::NONE)
	{
		this->m_willAdjust = false;
	}

	// Save and set provided variables
	this->m_relativePosition.m_x = x;
	this->m_relativePosition.m_y = y;

	// Create grid system based on the position type
	this->m_positionType = positionType;
	this->m_gridSystem = GridSystem(this->m_positionType);

	// Fetch position data
	this->m_originalPosition = this->m_gridSystem.getPosition(this->m_relativePosition, width, height);
	this->m_currentPosition = this->m_originalPosition;
}

//DONE
// Because we do not want widgets to scale outside of screen, we scale them based on what position type they have.
void GridPosition::scaleWidget(float percentage)
{
	AbsolutePosition newPosition = this->m_currentPosition;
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
		newPosition.m_right = m_currentPosition.m_left + this->m_originalPosition.m_width * multiplier;
	}

	if (this->checkIfBottomSideShouldScale())
	{
		newPosition.m_bottom = m_currentPosition.m_top + this->m_originalPosition.m_height * multiplier;
	}

	if (this->checkIfLeftSideShouldScale())
	{
		newPosition.m_left = m_currentPosition.m_right - this->m_originalPosition.m_width * multiplier;
	}

	if(this->checkIfTopSideShouldScale())
	{
		newPosition.m_top = m_currentPosition.m_bottom - this->m_originalPosition.m_width * multiplier;
	}

	// Special case scaling as they need the original percentage for these
	if (this->m_positionType == GRID_POSITION_TYPE::TOP) 
	{
		newPosition.m_bottom = m_currentPosition.m_top + this->m_originalPosition.m_height * percentage;
	}

	if (this->m_positionType == GRID_POSITION_TYPE::BOTTOM)
	{
		newPosition.m_top = m_currentPosition.m_bottom - this->m_originalPosition.m_width * percentage;
	}

	// Calculate the new size of it and set it as the current position
	newPosition.m_width = calculateWidth(newPosition);
	newPosition.m_height = calculateHeight(newPosition);
	this->m_currentPosition = newPosition;
}

//DONE
AbsolutePosition GridPosition::getCurrentPosition()
{
	return this->m_currentPosition;
}

//DONE
RelativePosition GridPosition::getRelativePosition()
{
	return this->m_relativePosition;
}

//DONE
GRID_POSITION_TYPE GridPosition::getGridPositionType()
{
	return this->m_positionType;
}

//DONE
D2D1_RECT_F GridPosition::getPosition()
{
	if (this->m_willAdjust) 
	{
		// Fetch so the position in the grid is correct
		this->m_currentPosition = this->m_gridSystem.getPosition(this->m_relativePosition, this->m_currentPosition.m_width, this->m_currentPosition.m_height);
	}

	// Return position in a format Direct2D supports
	return D2D1::Rect(
		this->m_currentPosition.m_left,
		this->m_currentPosition.m_top,
		this->m_currentPosition.m_right,
		this->m_currentPosition.m_bottom
	);
}

// This function is normally used when you manually want to have control of the position
// For example when a widget is within a widget
void GridPosition::changeCurrentPosition(float left, float right, float top, float bottom)
{
	this->m_willAdjust = false;
	this->m_currentPosition.m_left = left;
	this->m_currentPosition.m_right = right;
	this->m_currentPosition.m_top = top;
	this->m_currentPosition.m_bottom = bottom;
	this->m_currentPosition.m_width = calculateWidth(this->m_currentPosition);
	this->m_currentPosition.m_height = calculateHeight(this->m_currentPosition);;
}

//DONE
void GridPosition::changeGridPositionType(GRID_POSITION_TYPE positionType)
{
	// create a new grid system
	this->m_positionType = positionType;
	this->m_gridSystem = GridSystem(this->m_positionType);

	// update position
	this->m_originalPosition = this->m_gridSystem.getPosition(this->m_relativePosition, this->m_originalPosition.m_width, this->m_originalPosition.m_height);
	this->m_currentPosition = this->m_gridSystem.getPosition(this->m_relativePosition, this->m_currentPosition.m_width, this->m_currentPosition.m_height);
}

//--------------------------------------------------------------------------------------

float GridSystem::calculateYPosition(GRID_Y y) const
{
	// Do we need to impliment a special case for NONE?
	if (this->m_gridSystemType == GRID_POSITION_TYPE::BOTTOM_LEFT ||
		this->m_gridSystemType == GRID_POSITION_TYPE::BOTTOM_RIGHT ||
		this->m_gridSystemType == GRID_POSITION_TYPE::BOTTOM)
	{
		return this->m_origo.y - (static_cast<float>(y) * this->m_gridBlockSize);
	}
	else
	{
		return this->m_origo.y + (static_cast<float>(y) * this->m_gridBlockSize);
	}
}

float GridSystem::calculateXPosition(GRID_X x) const
{
	if(this->m_gridSystemType == GRID_POSITION_TYPE::TOP_RIGHT ||
	   this->m_gridSystemType == GRID_POSITION_TYPE::BOTTOM_RIGHT)
	{
		return this->m_origo.x - (static_cast<float>(x) * this->m_gridBlockSize);
	}
	else
	{
		return this->m_origo.x + (static_cast<float>(x) * this->m_gridBlockSize);
	}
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
		return D2D1::Point2F(this->m_windowWidth, 0.0f);
	
	if (this->m_gridSystemType == GRID_POSITION_TYPE::BOTTOM_LEFT)
		return D2D1::Point2F(0.0f, this->m_windowHeight);
	
	if (this->m_gridSystemType == GRID_POSITION_TYPE::BOTTOM_RIGHT)
		return D2D1::Point2F(this->m_windowWidth, this->m_windowHeight);
	
	if (this->m_gridSystemType == GRID_POSITION_TYPE::CENTER)
		return D2D1::Point2F((this->m_windowWidth * 0.5f) - (this->m_gridSize * 0.5f), (this->m_windowHeight * 0.5f) - (this->m_gridSize * 0.5f));
	
	if (this->m_gridSystemType == GRID_POSITION_TYPE::TOP)
		return D2D1::Point2F((this->m_windowWidth * 0.5f) - (this->m_gridSize * 0.5f), 0.0f);
	
	if (this->m_gridSystemType == GRID_POSITION_TYPE::BOTTOM)
		return D2D1::Point2F((this->m_windowWidth * 0.5f) - (this->m_gridSize * 0.5f), this->m_windowHeight);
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

void GridSystem::updateGridSystem(float windowWidth, float windowHeight)
{
	this->m_windowWidth = windowWidth;
	this->m_windowHeight = windowHeight;
	this->m_screenSize = calculateScreenCategory();
	this->m_origo = calculateOrigo();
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
