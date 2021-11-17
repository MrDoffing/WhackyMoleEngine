#include "pch.h"
#include "GridSystem.h"

float GridSystem::calculateYPosition(GRID_Y y) const
{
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
	return GRID_SIZE / BLOCK_AMOUNT;
}

D2D1_POINT_2F GridSystem::calculateOrigo() const
{

	if (this->m_gridSystemType == GRID_POSITION_TYPE::TOP_RIGHT)
		return D2D1::Point2F(static_cast<float>(Graphics::getInstance()->getScreenSize().x), 0.0f);

	else if (this->m_gridSystemType == GRID_POSITION_TYPE::BOTTOM_LEFT)
		return D2D1::Point2F(0.0f, static_cast<float>(Graphics::getInstance()->getScreenSize().y));

	else if (this->m_gridSystemType == GRID_POSITION_TYPE::BOTTOM_RIGHT)
		return D2D1::Point2F(static_cast<float>(Graphics::getInstance()->getScreenSize().x), static_cast<float>(Graphics::getInstance()->getScreenSize().y));

	else if (this->m_gridSystemType == GRID_POSITION_TYPE::CENTER)
	{
		return D2D1::Point2F((static_cast<float>(Graphics::getInstance()->getScreenSize().x) * 0.5f) - (GRID_SIZE * 0.5f), (static_cast<float>(Graphics::getInstance()->getScreenSize().y) * 0.5f) - (GRID_SIZE * 0.5f));
	}
	else if (this->m_gridSystemType == GRID_POSITION_TYPE::TOP)
		return D2D1::Point2F((static_cast<float>(Graphics::getInstance()->getScreenSize().x) * 0.5f) - (GRID_SIZE * 0.5f), 0.0f);
	
	else if (this->m_gridSystemType == GRID_POSITION_TYPE::BOTTOM)
		return D2D1::Point2F((static_cast<float>(Graphics::getInstance()->getScreenSize().x) * 0.5f) - (GRID_SIZE * 0.5f), static_cast<float>(Graphics::getInstance()->getScreenSize().y));
	
	else
		return D2D1::Point2F(0.0f, 0.0f);
}

SCREEN_CATEGORY GridSystem::calculateScreenCategory() const
{
	if (static_cast<float>(Graphics::getInstance()->getScreenSize().x) < 720.0f)
	{
		return SCREEN_CATEGORY::SMALL;
	}
	else if (static_cast<float>(Graphics::getInstance()->getScreenSize().x) > 2560.0f)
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
	this->m_screenSize = calculateScreenCategory();
	this->m_origo = calculateOrigo();
	this->m_gridBlockSize = this->calculateGridBlockSize();
}

void GridSystem::updateGridSystem()
{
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
		break;
	default:
		break;
	}

	newPosition.m_center = D2D1::Point2F(
		newPosition.m_left + (newPosition.m_width * 0.5f),
		newPosition.m_top + (newPosition.m_height * 0.5f)
	);

	return newPosition;
}
