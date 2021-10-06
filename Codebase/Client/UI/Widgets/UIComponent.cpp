#include "pch.h"
#include "UIComponent.h"

D2D1_RECT_F UIComponent::calculateGridPosition(GridPosition gridPosition) const
{
	float left = m_gridSystemMapX.find(gridPosition.m_leftRelative)->second;
	float right = m_gridSystemMapX.find(gridPosition.m_rightRelative)->second;
	float top = m_gridSystemMapY.find(gridPosition.m_topRelative)->second;
	float bottom = m_gridSystemMapY.find(gridPosition.m_bottomRelative)->second;

	return D2D1::RectF(left, top, right, bottom);
}

void UIComponent::createBrush(UINT32 hexColor, float opacity)
{
	HRESULT check = Graphics::getInstance()->get2DRenderTarget()->CreateSolidColorBrush(D2D1::ColorF(hexColor, opacity), &m_brush);
	if (FAILED(check))
	{
		ErrorLogger::logError("(UIComponent::createBrush) Failed using the renderTarget to create a brush!\n", check);
	}
}

void UIComponent::updateBrush(UINT32 hexColor, float opacity)
{
	this->m_brush.Get()->SetColor(D2D1::ColorF(hexColor, opacity));
}

void UIComponent::createGridSystem()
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

SCREEN_CATEGORY UIComponent::calculateScreenCategory() const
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

// We use events to make sure we only update the widgets when a new screen resulotion has been delegated.
// Rendering 2D is not very expensive, but it does not make sense to recreate objects every frame.
void UIComponent::onEvent(const Event* e)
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

		// Update all widgets
		this->update();
	}
}

// Creates a basic brush, color doesn't matter as it will be written over
UIComponent::UIComponent() noexcept
{
	EventListener::attach<DelegateResolutionEvent>();

	this->createBrush(0xffffff, 0.5f);

	this->m_windowWidth = static_cast<float>(Graphics::getInstance()->getScreenSize().x);
	this->m_windowHeight = static_cast<float>(Graphics::getInstance()->getScreenSize().y);

	this->m_gridBlockAmount = 21.0f;

	this->m_screenSize = calculateScreenCategory();
	this->m_xUnitSize = this->m_windowWidth / this->m_gridBlockAmount;
	this->m_yUnitSize = this->m_windowHeight / this->m_gridBlockAmount;

	this->createGridSystem();
}

// Helper function to render the grid system for widget positioning.
void UIComponent::renderGridSystem()
{
	this->updateBrush(0x63c4cc, 0.5f);
	for (float x = 0; x < this->m_windowWidth; x += this->m_xUnitSize)
	{
		Graphics::getInstance()->get2DRenderTarget()->DrawLine(
			D2D1::Point2F(x, 0.0f),
			D2D1::Point2F(x, this->m_windowHeight),
			m_brush.Get(),
			0.5f
		);
	}

	for (float y = 0; y < this->m_windowHeight; y += this->m_yUnitSize)
	{
		Graphics::getInstance()->get2DRenderTarget()->DrawLine(
			D2D1::Point2F(0.0f, y),
			D2D1::Point2F(this->m_windowWidth, y),
			m_brush.Get(),
			0.5f
		);
	}
}


WidgetColor::WidgetColor(Color baseColor, Color hoverColor, Color clickColor) noexcept
{
	this->m_base = baseColor;
	this->m_hover = hoverColor;
	this->m_click = clickColor;
}

void WidgetColor::setBaseColor(Color baseColor)
{
	this->m_base = baseColor;
}

void WidgetColor::setHoverColor(Color hoverColor)
{
	this->m_hover = hoverColor;
}

void WidgetColor::setClickColor(Color clickColor)
{
	this->m_click = clickColor;
}

Color WidgetColor::getBaseColor()
{
	return this->m_base;
}

Color WidgetColor::getHoverColor()
{
	return this->m_hover;
}

Color WidgetColor::getClickColor()
{
	return this->m_click;
}
