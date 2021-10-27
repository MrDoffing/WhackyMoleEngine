#include "pch.h"
#include "GridSystem.h"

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

AbsolutePosition GridSystem::getPosition(RelativePosition gridPosition, AbsolutePosition currentPosition, float width, float height)
{
	AbsolutePosition newPosition;
	float x = this->calculateXPosition(gridPosition.m_x);
	float y = this->calculateYPosition(gridPosition.m_y);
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
		newPosition = currentPosition;
		//newPosition.m_left = 300.0f;
		//newPosition.m_top = 300.0f;
		//newPosition.m_right = 350.0f;
		//newPosition.m_bottom = 350.0f;
		break;
	default:
		break;
	}
	return newPosition;
}
