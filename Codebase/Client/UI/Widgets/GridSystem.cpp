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
//float GridPosition::calculateWidth()
//{
//	float width = m_absolutePosition.m_right - m_absolutePosition.m_left;
//	if (width < 0) 
//	{
//		width = width * (-1.0f);
//	}
//	return width;
//}
//
//float GridPosition::calculateHeight()
//{
//	float height = m_absolutePosition.m_bottom - m_absolutePosition.m_top;
//	if (height < 0)
//	{
//		height = height * (-1.0f);
//	}
//	return height;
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
//}
//
//void GridPosition::onEvent(const Event* e)
//{
//	EventID id = e->getID();
//	// This event should only be sent out whenever a change has been made
//	if (DelegateResolutionEvent::getEventID() == id)
//	{
//		const DelegateResolutionEvent* v = static_cast<const DelegateResolutionEvent*>(e);
//		this->m_windowWidth = static_cast<float>(v->clientWidth);
//		this->m_windowHeight = static_cast<float>(v->clientHeight);
//
//		// Calculate new unit size
//		this->m_screenSize = calculateScreenCategory();
//		this->m_xUnitSize = this->m_windowWidth / this->m_gridBlockAmount;
//		this->m_yUnitSize = this->m_windowHeight / this->m_gridBlockAmount;
//
//		// Create new gridsystem
//		this->createGridSystem();
//	}
//}
//
//SCREEN_CATEGORY GridPosition::calculateScreenCategory() const
//{
//	if (this->m_windowWidth < 720.0f)
//	{
//		return SCREEN_CATEGORY::SMALL;
//	}
//	else if (this->m_windowWidth > 2560.0f)
//	{
//		return SCREEN_CATEGORY::LARGE;
//	}
//	else
//	{
//		return SCREEN_CATEGORY::MEDIUM;
//	}
//}
//
//// widget will scale with the screen. RELATIVE_GRID, ANY POSITION 
//GridPosition::GridPosition(GRID_X left, GRID_X right, GRID_Y top, GRID_Y bottom)
//{
//	EventListener::attach<DelegateResolutionEvent>();
//
//	//Define everything related to the grid system
//	this->m_gridMode = GRID_MODE::RELATIVE_GRID;
//	this->m_gridBlockAmount = BLOCK_AMOUNT;
//	this->m_positionType = GRID_POSITION_TYPE::NONE;
//
//	this->m_windowWidth = static_cast<float>(Graphics::getInstance()->getScreenSize().x);
//	this->m_windowHeight = static_cast<float>(Graphics::getInstance()->getScreenSize().y);
//	this->m_xUnitSize = this->m_windowWidth / this->m_gridBlockAmount;
//	this->m_yUnitSize = this->m_windowHeight / this->m_gridBlockAmount;
//	this->m_screenSize = calculateScreenCategory();
//
//	// Save and set provided variables
//	this->m_relativePosition.m_left = left;
//	this->m_relativePosition.m_right = right;
//	this->m_relativePosition.m_top = top;
//	this->m_relativePosition.m_bottom = bottom;
//
//	this->m_absolutePosition.m_left = 0.0f;
//	this->m_absolutePosition.m_right = 0.0f;
//	this->m_absolutePosition.m_top = 0.0f;
//	this->m_absolutePosition.m_bottom = 0.0f;
//	this->m_absolutePosition.m_width = calculateWidth();
//	this->m_absolutePosition.m_height = calculateHeight();
//	this->m_originalSize = this->m_absolutePosition;
//
//	// Create grid system
//	this->createGridSystem();
//}
//
//// widget has a position that will readjust with the screen, but the widget size is in pixels. POSITION_GRID, TOP_LEFT
//GridPosition::GridPosition(GRID_X left, float right, GRID_Y top, float bottom)
//{
//	EventListener::attach<DelegateResolutionEvent>();
//
//	//Define everything related to the grid system
//	this->m_gridMode = GRID_MODE::POSITION_GRID;
//	this->m_gridBlockAmount = BLOCK_AMOUNT;
//	this->m_positionType = GRID_POSITION_TYPE::TOP_LEFT;
//
//	this->m_windowWidth = static_cast<float>(Graphics::getInstance()->getScreenSize().x);
//	this->m_windowHeight = static_cast<float>(Graphics::getInstance()->getScreenSize().y);
//	this->m_xUnitSize = this->m_windowWidth / this->m_gridBlockAmount;
//	this->m_yUnitSize = this->m_windowHeight / this->m_gridBlockAmount;
//	this->m_screenSize = calculateScreenCategory();
//
//	// Save and set provided variables
//	this->m_relativePosition.m_left = left;
//	this->m_relativePosition.m_right = GRID_X::XNONE;
//	this->m_relativePosition.m_top = top;
//	this->m_relativePosition.m_bottom = GRID_Y::YNONE;
//
//	this->m_absolutePosition.m_left = 0.0f;
//	this->m_absolutePosition.m_right = right;
//	this->m_absolutePosition.m_top = 0.0f;
//	this->m_absolutePosition.m_bottom = bottom;
//	this->m_absolutePosition.m_width = calculateWidth();
//	this->m_absolutePosition.m_height = calculateHeight();
//	this->m_originalSize = this->m_absolutePosition;
//
//	// Create grid system
//	this->createGridSystem();
//}
//
//// widget has a position that will readjust with the screen, but the widget size is in pixels. POSITION_GRID, TOP_RIGHT
//GridPosition::GridPosition(float left, GRID_X right, GRID_Y top, float bottom)
//{
//	EventListener::attach<DelegateResolutionEvent>();
//
//	//Define everything related to the grid system
//	this->m_gridMode = GRID_MODE::POSITION_GRID;
//	this->m_gridBlockAmount = BLOCK_AMOUNT;
//	this->m_positionType = GRID_POSITION_TYPE::TOP_RIGHT;
//
//	this->m_windowWidth = static_cast<float>(Graphics::getInstance()->getScreenSize().x);
//	this->m_windowHeight = static_cast<float>(Graphics::getInstance()->getScreenSize().y);
//	this->m_xUnitSize = this->m_windowWidth / this->m_gridBlockAmount;
//	this->m_yUnitSize = this->m_windowHeight / this->m_gridBlockAmount;
//	this->m_screenSize = calculateScreenCategory();
//
//	// Save and set provided variables
//	this->m_relativePosition.m_left = GRID_X::XNONE;
//	this->m_relativePosition.m_right = right;
//	this->m_relativePosition.m_top = top;
//	this->m_relativePosition.m_bottom = GRID_Y::YNONE;
//
//	this->m_absolutePosition.m_left = left;
//	this->m_absolutePosition.m_right = 0.0f;
//	this->m_absolutePosition.m_top = 0.0f;
//	this->m_absolutePosition.m_bottom = bottom;
//	this->m_absolutePosition.m_width = calculateWidth();
//	this->m_absolutePosition.m_height = calculateHeight();
//	this->m_originalSize = this->m_absolutePosition;
//
//	// Create grid system
//	this->createGridSystem();
//}
//
//// widget has a position that will readjust with the screen, but the widget size is in pixels. POSITION_GRID, BOTTOM_LEFT 
//GridPosition::GridPosition(GRID_X left, float right, float top, GRID_Y bottom)
//{
//	EventListener::attach<DelegateResolutionEvent>();
//
//	//Define everything related to the grid system
//	this->m_gridMode = GRID_MODE::POSITION_GRID;
//	this->m_gridBlockAmount = BLOCK_AMOUNT;
//	this->m_positionType = GRID_POSITION_TYPE::BOTTOM_LEFT;
//
//	this->m_windowWidth = static_cast<float>(Graphics::getInstance()->getScreenSize().x);
//	this->m_windowHeight = static_cast<float>(Graphics::getInstance()->getScreenSize().y);
//	this->m_xUnitSize = this->m_windowWidth / this->m_gridBlockAmount;
//	this->m_yUnitSize = this->m_windowHeight / this->m_gridBlockAmount;
//	this->m_screenSize = calculateScreenCategory();
//
//	// Save and set provided variables
//	this->m_relativePosition.m_left = left;
//	this->m_relativePosition.m_right = GRID_X::XNONE;
//	this->m_relativePosition.m_top = GRID_Y::YNONE;
//	this->m_relativePosition.m_bottom = bottom;
//
//	this->m_absolutePosition.m_left = 0.0f;
//	this->m_absolutePosition.m_right = right;
//	this->m_absolutePosition.m_top = top;
//	this->m_absolutePosition.m_bottom = 0.0f;
//	this->m_absolutePosition.m_width = calculateWidth();
//	this->m_absolutePosition.m_height = calculateHeight();
//	this->m_originalSize = this->m_absolutePosition;
//
//	// Create grid system
//	this->createGridSystem();
//}
//
//// widget has a position that will readjust with the screen, but the widget size is in pixels. POSITION_GRID, BOTTOM_RIGHT
//GridPosition::GridPosition(float left, GRID_X right, float top, GRID_Y bottom)
//{
//	EventListener::attach<DelegateResolutionEvent>();
//
//	//Define everything related to the grid system
//	this->m_gridMode = GRID_MODE::POSITION_GRID;
//	this->m_gridBlockAmount = BLOCK_AMOUNT;
//	this->m_positionType = GRID_POSITION_TYPE::BOTTOM_RIGHT;
//
//	this->m_windowWidth = static_cast<float>(Graphics::getInstance()->getScreenSize().x);
//	this->m_windowHeight = static_cast<float>(Graphics::getInstance()->getScreenSize().y);
//	//this->m_xUnitSize = this->m_windowWidth / this->m_gridBlockAmount;
//	//this->m_yUnitSize = this->m_windowHeight / this->m_gridBlockAmount;
//	this->m_screenSize = calculateScreenCategory();
//
//	// Save and set provided variables
//	this->m_relativePosition.m_left = GRID_X::XNONE;
//	this->m_relativePosition.m_right = right;
//	this->m_relativePosition.m_top = GRID_Y::YNONE;
//	this->m_relativePosition.m_bottom = bottom;
//
//	this->m_absolutePosition.m_left = left;
//	this->m_absolutePosition.m_right = 0.0f;
//	this->m_absolutePosition.m_top = top;
//	this->m_absolutePosition.m_bottom = 0.0f;
//	this->m_absolutePosition.m_width = calculateWidth();
//	this->m_absolutePosition.m_height = calculateHeight();
//	this->m_originalSize = this->m_absolutePosition;
//
//	// Create grid system
//	this->createGridSystem();
//}
//
//// widget has a position that will readjust with the screen, but the widget size is in pixels. POSITION_GRID, TOP
//GridPosition::GridPosition(float left, float right, float bottom, GRID_X xPosition, GRID_Y yPosition)
//{
//	EventListener::attach<DelegateResolutionEvent>();
//
//	//Define everything related to the grid system
//	this->m_gridMode = GRID_MODE::POSITION_GRID;
//	this->m_gridBlockAmount = BLOCK_AMOUNT;
//	this->m_positionType = GRID_POSITION_TYPE::TOP;
//
//	this->m_windowWidth = static_cast<float>(Graphics::getInstance()->getScreenSize().x);
//	this->m_windowHeight = static_cast<float>(Graphics::getInstance()->getScreenSize().y);
//	//this->m_xUnitSize = this->m_windowWidth / this->m_gridBlockAmount;
//	//this->m_yUnitSize = this->m_windowHeight / this->m_gridBlockAmount;
//	this->m_screenSize = calculateScreenCategory();
//
//	// Save and set provided variables
//	this->m_relativePosition.m_left = xPosition;
//	this->m_relativePosition.m_right = xPosition;
//	this->m_relativePosition.m_top = yPosition;
//	this->m_relativePosition.m_bottom = yPosition;
//
//	this->m_absolutePosition.m_left = left;
//	this->m_absolutePosition.m_right = right;
//	this->m_absolutePosition.m_top = 0.0f;
//	this->m_absolutePosition.m_bottom = bottom;
//	this->m_absolutePosition.m_width = calculateWidth();
//	this->m_absolutePosition.m_height = calculateHeight();
//	this->m_originalSize = this->m_absolutePosition;
//
//	// Create grid system
//	this->createGridSystem();
//}
//
//// widget has a position that will readjust with the screen, but the widget size is in pixels. POSITION_GRID, CENTER
//GridPosition::GridPosition(GRID_X xPosition, GRID_Y yPosition, float left, float right, float top, float bottom)
//{
//	EventListener::attach<DelegateResolutionEvent>();
//
//	//Define everything related to the grid system
//	this->m_gridMode = GRID_MODE::POSITION_GRID;
//	this->m_gridBlockAmount = BLOCK_AMOUNT;
//	this->m_positionType = GRID_POSITION_TYPE::CENTER;
//
//	this->m_windowWidth = static_cast<float>(Graphics::getInstance()->getScreenSize().x);
//	this->m_windowHeight = static_cast<float>(Graphics::getInstance()->getScreenSize().y);
//	//this->m_xUnitSize = this->m_windowWidth / this->m_gridBlockAmount;
//	//this->m_yUnitSize = this->m_windowHeight / this->m_gridBlockAmount;
//	this->m_screenSize = calculateScreenCategory();
//
//	// Save and set provided variables
//	this->m_relativePosition.m_left = xPosition;
//	this->m_relativePosition.m_right = xPosition;
//	this->m_relativePosition.m_top = yPosition;
//	this->m_relativePosition.m_bottom = yPosition;
//
//	this->m_absolutePosition.m_left = left;
//	this->m_absolutePosition.m_right = right;
//	this->m_absolutePosition.m_top = top;
//	this->m_absolutePosition.m_bottom = bottom;
//	this->m_absolutePosition.m_width = calculateWidth();
//	this->m_absolutePosition.m_height = calculateHeight();
//	this->m_originalSize = this->m_absolutePosition;
//
//	// Create grid system
//	this->createGridSystem();
//}
//
//// widget has a position that will readjust with the screen, but the widget size is in pixels. POSITION_GRID, BOTTOM
//GridPosition::GridPosition(GRID_X xPosition, GRID_Y yPosition, float left, float right, float top)
//{
//	EventListener::attach<DelegateResolutionEvent>();
//
//	//Define everything related to the grid system
//	this->m_gridMode = GRID_MODE::POSITION_GRID;
//	this->m_gridBlockAmount = BLOCK_AMOUNT;
//	this->m_positionType = GRID_POSITION_TYPE::BOTTOM;
//
//	this->m_windowWidth = static_cast<float>(Graphics::getInstance()->getScreenSize().x);
//	this->m_windowHeight = static_cast<float>(Graphics::getInstance()->getScreenSize().y);
//	this->m_xUnitSize = this->m_windowWidth / this->m_gridBlockAmount;
//	this->m_yUnitSize = this->m_windowHeight / this->m_gridBlockAmount;
//	this->m_screenSize = calculateScreenCategory();
//
//	// Save and set provided variables
//	this->m_relativePosition.m_left = xPosition;
//	this->m_relativePosition.m_right = xPosition;
//	this->m_relativePosition.m_top = yPosition;
//	this->m_relativePosition.m_bottom = yPosition;
//
//	this->m_absolutePosition.m_left = left;
//	this->m_absolutePosition.m_right = right;
//	this->m_absolutePosition.m_top = top;
//	this->m_absolutePosition.m_bottom = 0.0f;
//	this->m_absolutePosition.m_width = calculateWidth();
//	this->m_absolutePosition.m_height = calculateHeight();
//	this->m_originalSize = this->m_absolutePosition;
//
//	// Create grid system
//	this->createGridSystem();
//}
//
//// widget has a locked position in pixels, and does not consider the screen size. ABSOLUTE_GRID, NONE
//GridPosition::GridPosition(float left, float right, float top, float bottom)
//{
//	EventListener::attach<DelegateResolutionEvent>();
//
//	//Define everything related to the grid system
//	this->m_gridMode = GRID_MODE::ABSOLUTE_GRID;
//	this->m_gridBlockAmount = BLOCK_AMOUNT;
//	this->m_positionType = GRID_POSITION_TYPE::CENTER;
//
//	this->m_windowWidth = static_cast<float>(Graphics::getInstance()->getScreenSize().x);
//	this->m_windowHeight = static_cast<float>(Graphics::getInstance()->getScreenSize().y);
//	//this->m_xUnitSize = this->m_windowWidth / this->m_gridBlockAmount;
//	//this->m_yUnitSize = this->m_windowHeight / this->m_gridBlockAmount;
//	this->m_screenSize = calculateScreenCategory();
//
//	// Save and set provided variables
//	this->m_relativePosition.m_left = GRID_X::XNONE;
//	this->m_relativePosition.m_right = GRID_X::XNONE;
//	this->m_relativePosition.m_top = GRID_Y::YNONE;
//	this->m_relativePosition.m_bottom = GRID_Y::YNONE;
//
//	this->m_absolutePosition.m_left = left;
//	this->m_absolutePosition.m_right = right;
//	this->m_absolutePosition.m_top = top;
//	this->m_absolutePosition.m_bottom = bottom;
//	this->m_absolutePosition.m_width = calculateWidth();
//	this->m_absolutePosition.m_height = calculateHeight();
//	this->m_originalSize = this->m_absolutePosition;
//
//	// Create grid system
//	this->createGridSystem();
//}
//
//void GridPosition::scaleWidget(float percentage)
//{
//	float left = m_absolutePosition.m_left;
//	float right = m_absolutePosition.m_right;
//	float top = m_absolutePosition.m_top;
//	float bottom = m_absolutePosition.m_bottom;
//
//	if (this->m_positionType == GRID_POSITION_TYPE::TOP_LEFT)
//	{
//		right = left + this->m_originalSize.m_width * percentage;
//		bottom = top + this->m_originalSize.m_height * percentage;
//	}
//	else if (this->m_positionType == GRID_POSITION_TYPE::TOP_RIGHT)
//	{
//		bottom = top + this->m_originalSize.m_height * percentage;
//		left = right - this->m_originalSize.m_width * percentage;
//	}
//	else if (this->m_positionType == GRID_POSITION_TYPE::BOTTOM_LEFT)
//	{
//		right = left + this->m_originalSize.m_width * percentage;
//		top = bottom - this->m_originalSize.m_height * percentage;
//	}
//	else if (this->m_positionType == GRID_POSITION_TYPE::BOTTOM_RIGHT)
//	{
//		top = bottom - this->m_originalSize.m_height * percentage;
//		left = right - this->m_originalSize.m_width * percentage;
//	}
//	else if (this->m_positionType == GRID_POSITION_TYPE::TOP)
//	{
//		float multiplier = percentage * 0.5f;
//		bottom = top + this->m_originalSize.m_height * percentage;
//		right = left + this->m_originalSize.m_width * multiplier;
//		left = right - this->m_originalSize.m_width * multiplier;
//	}
//	else if (this->m_positionType == GRID_POSITION_TYPE::BOTTOM)
//	{
//		float multiplier = percentage * 0.5f;
//		right = left + this->m_originalSize.m_width * multiplier;
//		top = bottom - this->m_originalSize.m_height * percentage;
//		left = right - this->m_originalSize.m_width * multiplier;
//	}
//	else if (this->m_positionType == GRID_POSITION_TYPE::CENTER || this->m_positionType == GRID_POSITION_TYPE::NONE)
//	{
//		float multiplier = percentage * 0.5f;
//		left = right - this->m_originalSize.m_width * multiplier;
//		right = left + this->m_originalSize.m_width * multiplier;
//		top = bottom - this->m_originalSize.m_height * multiplier;
//		bottom = top + this->m_originalSize.m_height * multiplier;
//	}
//	this->m_absolutePosition.m_left = left;
//	this->m_absolutePosition.m_right = right;
//	this->m_absolutePosition.m_top = top;
//	this->m_absolutePosition.m_bottom = bottom;
//	this->m_absolutePosition.m_width = calculateWidth();
//	this->m_absolutePosition.m_height = calculateHeight();
//}
//
//AbsolutePosition GridPosition::getOriginalSize()
//{
//	return m_originalSize;
//}
//
//AbsolutePosition GridPosition::getAbsolute()
//{
//	return this->m_absolutePosition;
//}
//
//RelativePosition GridPosition::getRelative()
//{
//	return this->m_relativePosition;
//}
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
//
//void GridPosition::changeGridPositionType(GRID_POSITION_TYPE positionType)
//{
//	this->m_positionType = positionType;
//}
//
//void GridPosition::updateSize(float left, float right, float top, float bottom)
//{
//	this->m_absolutePosition.m_left = left;
//	this->m_absolutePosition.m_right = right;
//	this->m_absolutePosition.m_top = top;
//	this->m_absolutePosition.m_bottom = bottom;
//	this->m_absolutePosition.m_width = calculateWidth();
//	this->m_absolutePosition.m_height = calculateHeight();
//}
//
//GRID_POSITION_TYPE GridPosition::getGridPositionType()
//{
//	return this->m_positionType;
//}
//
//// Function used to fetch the position of an object
//D2D1_RECT_F GridPosition::getPosition()
//{
//	if (this->m_gridMode == GRID_MODE::POSITION_GRID)
//	{
//		return calculatePositionGridSize();
//	}
//	else if (this->m_gridMode == GRID_MODE::RELATIVE_GRID)
//	{
//		return calculateRelativeGridSize();
//	}
//	else 
//	{
//		return calculateAbsoluteGridSize();
//	}
//}
//
//float GridPosition::getXUnitSize()
//{
//	return this->m_xUnitSize;
//}
//
//float GridPosition::getYUnitSize()
//{
//	return this->m_yUnitSize;
//}
