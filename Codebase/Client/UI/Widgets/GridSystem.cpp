#include "pch.h"
#include "GridSystem.h"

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

void GridPosition::onEvent(const Event* e)
{
	EventID id = e->getID();
	// This event should only be sent out whenever a change has been made
	if (DelegateResolutionEvent::getEventID() == id)
	{
		const DelegateResolutionEvent* v = static_cast<const DelegateResolutionEvent*>(e);
		this->m_gridSystem.updateGridSystem(static_cast<float>(v->clientWidth), static_cast<float>(v->clientHeight));

		this->m_originalPosition = this->m_gridSystem.getPosition(this->m_relativePosition, this->m_originalPosition.m_width, this->m_originalPosition.m_height);
		this->m_currentPosition = this->m_gridSystem.getPosition(this->m_relativePosition, this->m_currentPosition.m_width, this->m_currentPosition.m_height);
	}
}

// Default constructor that should be used whenever a new widget object has to be created in a state
GridPosition::GridPosition(GRID_X x, GRID_Y y, float width, float height, GRID_POSITION_TYPE positionType)
{
	EventListener::attach<DelegateResolutionEvent>();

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

// Special constructor for when a widget is created within a widget as we do not want it to readjust without it's parent element
GridPosition::GridPosition(float left, float right, float top, float bottom)
{
	EventListener::attach<DelegateResolutionEvent>();

	// Set so we do not use the grid at all
	this->m_willAdjust = false;
	this->m_relativePosition.m_x = GRID_X::XNONE;
	this->m_relativePosition.m_y = GRID_Y::YNONE;
	this->m_positionType = GRID_POSITION_TYPE::NONE;
	this->m_gridSystem = GridSystem(this->m_positionType);

	// Fetch position data
	this->m_originalPosition.m_left = left;
	this->m_originalPosition.m_right = right;
	this->m_originalPosition.m_top = top;
	this->m_originalPosition.m_bottom = bottom;
	this->m_originalPosition.m_width = calculateWidth(this->m_originalPosition);
	this->m_originalPosition.m_height = calculateHeight(this->m_originalPosition);;
	this->m_currentPosition = this->m_originalPosition;
}

// Because we do not want widgets to scale outside of screen, we scale them based on what position type they have.
void GridPosition::scaleWidget(float percentage)
{
	AbsolutePosition newPosition = this->m_currentPosition;
	float multiplier = percentage;

	D2D1_POINT_2F center = D2D1::Point2F(
		m_currentPosition.m_left - this->m_currentPosition.m_width * 0.5f,
		m_currentPosition.m_top + this->m_currentPosition.m_height * 0.5f
	);

	if (this->m_willAdjust) 
	{
		//Depending on what type we might need to readjust the scale to make sure it does not scale twice as big as other widgets
		if (this->checkIfPercentageChange())
		{
			multiplier = percentage * 0.5f;
		}

		// Once we have the multiplier we can scale the widget based on it position type
		if (this->checkIfRightSideShouldScale())
		{
			newPosition.m_right = this->m_currentPosition.m_left + this->m_originalPosition.m_width * multiplier;
		}

		if (this->checkIfBottomSideShouldScale())
		{
			newPosition.m_bottom = this->m_currentPosition.m_top + this->m_originalPosition.m_height * multiplier;
		}

		if (this->checkIfLeftSideShouldScale())
		{
			newPosition.m_left = this->m_currentPosition.m_right - this->m_originalPosition.m_width * multiplier;
		}

		if (this->checkIfTopSideShouldScale())
		{
			newPosition.m_top = this->m_currentPosition.m_bottom - this->m_originalPosition.m_height * multiplier;
		}

		// Special case scaling as they need the original percentage for these
		if (this->m_positionType == GRID_POSITION_TYPE::TOP)
		{
			newPosition.m_right = center.x + this->m_originalPosition.m_width * multiplier;
			newPosition.m_left = center.x - this->m_originalPosition.m_width * multiplier;
			newPosition.m_bottom = m_currentPosition.m_top + this->m_originalPosition.m_height * percentage;
		}
		else if (this->m_positionType == GRID_POSITION_TYPE::BOTTOM)
		{
			newPosition.m_right = center.x + this->m_originalPosition.m_width * multiplier;
			newPosition.m_left = center.x - this->m_originalPosition.m_width * multiplier;
			newPosition.m_top = m_currentPosition.m_bottom - this->m_originalPosition.m_width * percentage;
		}
		else if (this->m_positionType == GRID_POSITION_TYPE::CENTER)
		{
			newPosition.m_right = center.x + this->m_originalPosition.m_width * multiplier;
			newPosition.m_left = center.x - this->m_originalPosition.m_width * multiplier;
			newPosition.m_top = center.y - this->m_originalPosition.m_height * multiplier;
			newPosition.m_bottom = center.y + this->m_originalPosition.m_height * multiplier;
		}

		// Calculate the new size of it and set it as the current position
		newPosition.m_width = calculateWidth(newPosition);
		newPosition.m_height = calculateHeight(newPosition);
		this->m_currentPosition = newPosition;
	}
}

AbsolutePosition GridPosition::getCurrentPosition()
{
	return this->m_currentPosition;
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

void GridPosition::setAdjustable(bool adjustable)
{
	this->m_willAdjust = adjustable;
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
	if (this->m_gridSystemType == GRID_POSITION_TYPE::TOP_RIGHT)
		return D2D1::Point2F(this->m_windowWidth, 0.0f);
	
	else if (this->m_gridSystemType == GRID_POSITION_TYPE::BOTTOM_LEFT)
		return D2D1::Point2F(0.0f, this->m_windowHeight);
	
	else if (this->m_gridSystemType == GRID_POSITION_TYPE::BOTTOM_RIGHT)
		return D2D1::Point2F(this->m_windowWidth, this->m_windowHeight);
	
	else if (this->m_gridSystemType == GRID_POSITION_TYPE::CENTER)
		return D2D1::Point2F((this->m_windowWidth * 0.5f) - (this->m_gridSize * 0.5f), (this->m_windowHeight * 0.5f) - (this->m_gridSize * 0.5f));
	
	else if (this->m_gridSystemType == GRID_POSITION_TYPE::TOP)
		return D2D1::Point2F((this->m_windowWidth * 0.5f) - (this->m_gridSize * 0.5f), 0.0f);
	
	else if (this->m_gridSystemType == GRID_POSITION_TYPE::BOTTOM)
		return D2D1::Point2F((this->m_windowWidth * 0.5f) - (this->m_gridSize * 0.5f), this->m_windowHeight);
	
	else
		return D2D1::Point2F(0.0f, 0.0f);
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
	newPosition.m_width = width;
	newPosition.m_height = height;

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
		newPosition.m_left = x - (width * 0.5f);
		newPosition.m_right = x + (width * 0.5f);
		newPosition.m_top = y - (height * 0.5f);
		newPosition.m_bottom = y + (height * 0.5f);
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
