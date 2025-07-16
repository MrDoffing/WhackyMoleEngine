#include "pch.h"
#include "GridPosition.h"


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

D2D1_POINT_2F GridPosition::calculateCenterPosition(AbsolutePosition position)
{
	return D2D1::Point2F(
		position.m_left + (position.m_width * 0.5f),
		position.m_top + (position.m_height * 0.5f)
	);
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
		this->m_gridSystem.updateGridSystem();

		this->m_originalPosition = this->m_gridSystem.getPosition(this->m_relativePosition, this->m_currentPosition, this->m_originalPosition.m_width, this->m_originalPosition.m_height);
		this->m_currentPosition = this->m_gridSystem.getPosition(this->m_relativePosition, this->m_currentPosition, this->m_currentPosition.m_width, this->m_currentPosition.m_height);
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
		this->m_currentPosition.m_left = 0.0f;
		this->m_currentPosition.m_right = width;
		this->m_currentPosition.m_top = 0.0f;
		this->m_currentPosition.m_bottom = height;
		this->m_currentPosition.m_width = width;
		this->m_currentPosition.m_height = height;
		this->m_currentPosition.m_center = calculateCenterPosition(this->m_currentPosition);
	}

	// Save and set provided variables
	this->m_relativePosition.m_x = x;
	this->m_relativePosition.m_y = y;

	// Create grid system based on the position type
	this->m_positionType = positionType;
	this->m_gridSystem = GridSystem(this->m_positionType);

	// Fetch position data
	this->m_originalPosition = this->m_gridSystem.getPosition(this->m_relativePosition, this->m_currentPosition, width, height);
	this->m_originalPosition.m_center = calculateCenterPosition(this->m_originalPosition);
	this->m_currentPosition = this->m_originalPosition;
	m_origin = float2(m_originalPosition.m_center.x, m_originalPosition.m_center.y);
}

// Special constructor for when a widget is created within a widget as we do not want it to readjust without it's parent element
GridPosition::GridPosition(float left, float top, float right, float bottom)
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
	this->m_originalPosition.m_height = calculateHeight(this->m_originalPosition);
	this->m_originalPosition.m_center = calculateCenterPosition(this->m_originalPosition);
	this->m_currentPosition = this->m_originalPosition;
	m_origin = float2(m_originalPosition.m_center.x, m_originalPosition.m_center.y);
}

GridPosition::GridPosition(float2 position, float2 size, HorAlign horAlign, VerAlign verAlign)
{
	EventListener::attach<DelegateResolutionEvent>();

	// Set so we do not use the grid at all
	this->m_willAdjust = false;
	this->m_relativePosition.m_x = GRID_X::XNONE;
	this->m_relativePosition.m_y = GRID_Y::YNONE;
	this->m_positionType = GRID_POSITION_TYPE::NONE;
	this->m_gridSystem = GridSystem(this->m_positionType);

	// Fetch position data
	float2 topLeftCorner = position - size * float2((float)horAlign, (float)verAlign) * 0.5f;
	float2 bottomRightCorner = topLeftCorner + size;
	this->m_originalPosition.m_left = topLeftCorner.x;
	this->m_originalPosition.m_right = bottomRightCorner.x;
	this->m_originalPosition.m_top = topLeftCorner.y;
	this->m_originalPosition.m_bottom = bottomRightCorner.y;
	this->m_originalPosition.m_width = calculateWidth(this->m_originalPosition);
	this->m_originalPosition.m_height = calculateHeight(this->m_originalPosition);
	this->m_originalPosition.m_center = calculateCenterPosition(this->m_originalPosition);
	this->m_currentPosition = this->m_originalPosition;
	m_origin = position;
}

GridPosition::GridPosition(const D2D1_RECT_F& rect)
{
	EventListener::attach<DelegateResolutionEvent>();

	// Set so we do not use the grid at all
	this->m_willAdjust = false;
	this->m_relativePosition.m_x = GRID_X::XNONE;
	this->m_relativePosition.m_y = GRID_Y::YNONE;
	this->m_positionType = GRID_POSITION_TYPE::NONE;
	this->m_gridSystem = GridSystem(this->m_positionType);

	// Fetch position data
	this->m_originalPosition.m_left = rect.left;
	this->m_originalPosition.m_right = rect.right;
	this->m_originalPosition.m_top = rect.top;
	this->m_originalPosition.m_bottom = rect.bottom;
	this->m_originalPosition.m_width = calculateWidth(this->m_originalPosition);
	this->m_originalPosition.m_height = calculateHeight(this->m_originalPosition);
	this->m_originalPosition.m_center = calculateCenterPosition(this->m_originalPosition);
	this->m_currentPosition = this->m_originalPosition;
	m_origin = float2(m_originalPosition.m_center.x, m_originalPosition.m_center.y);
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
		newPosition.m_center = calculateCenterPosition(newPosition);
		this->m_currentPosition = newPosition;
	}
}

AbsolutePosition GridPosition::getAbsolutePosition()
{
	return this->m_currentPosition;
}

RelativePosition GridPosition::getRelativePosition()
{
	return this->m_relativePosition;
}

float2 GridPosition::getOrigin()
{
	return m_origin;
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
		this->m_currentPosition = this->m_gridSystem.getPosition(this->m_relativePosition, this->m_currentPosition, this->m_currentPosition.m_width, this->m_currentPosition.m_height);
	}

	// Return position in a format Direct2D supports
	return D2D1::RectF(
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
D2D1_RECT_F GridPosition::setAboslutePosition(float x, float y)
{
	this->setGridPositionType(GRID_POSITION_TYPE::NONE);
	this->m_willAdjust = false;
	this->m_currentPosition.m_left = x - (this->m_currentPosition.m_width * 0.5f);
	this->m_currentPosition.m_right = x + (this->m_currentPosition.m_width * 0.5f);
	this->m_currentPosition.m_top = y - (this->m_currentPosition.m_height * 0.5f);
	this->m_currentPosition.m_bottom = y + (this->m_currentPosition.m_height * 0.5f);
	this->m_currentPosition.m_width = calculateWidth(this->m_currentPosition);
	this->m_currentPosition.m_height = calculateHeight(this->m_currentPosition);
	this->m_currentPosition.m_center = calculateCenterPosition(this->m_currentPosition);

	return D2D1::Rect(
		this->m_currentPosition.m_left,
		this->m_currentPosition.m_top,
		this->m_currentPosition.m_right,
		this->m_currentPosition.m_bottom
	);
}

// This function is normally used when you manually want to have control of the position
D2D1_RECT_F GridPosition::setAboslutePosition(float left, float right, float top, float bottom)
{
	this->setGridPositionType(GRID_POSITION_TYPE::NONE);
	this->m_willAdjust = false;
	this->m_currentPosition.m_left = left;
	this->m_currentPosition.m_right = right;
	this->m_currentPosition.m_top = top;
	this->m_currentPosition.m_bottom = bottom;
	this->m_currentPosition.m_width = calculateWidth(this->m_currentPosition);
	this->m_currentPosition.m_height = calculateHeight(this->m_currentPosition);
	this->m_currentPosition.m_center = calculateCenterPosition(this->m_currentPosition);

	return D2D1::Rect(
		this->m_currentPosition.m_left,
		this->m_currentPosition.m_top,
		this->m_currentPosition.m_right,
		this->m_currentPosition.m_bottom
	);
}

void GridPosition::setGridPositionType(GRID_POSITION_TYPE positionType)
{
	// create a new grid system
	this->m_positionType = positionType;
	this->m_gridSystem = GridSystem(this->m_positionType);

	// update position
	this->m_originalPosition = this->m_gridSystem.getPosition(this->m_relativePosition, this->m_currentPosition, this->m_originalPosition.m_width, this->m_originalPosition.m_height);
	this->m_currentPosition = this->m_gridSystem.getPosition(this->m_relativePosition, this->m_currentPosition, this->m_currentPosition.m_width, this->m_currentPosition.m_height);
}
