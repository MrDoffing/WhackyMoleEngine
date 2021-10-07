#include "pch.h"
#include "UIComponent.h"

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

// We use events to make sure we only update the widgets when a new screen resulotion has been delegated.
// Rendering 2D is not very expensive, but it does not make sense to recreate objects every frame.
void UIComponent::onEvent(const Event* e)
{
	EventID id = e->getID();
	// This event should only be sent out whenever a change has been made
	if (DelegateResolutionEvent::getEventID() == id)
	{
		// Update all widgets
		this->update();
	}
	else if (DelegateUIScaleEvent::getEventID() == id)
	{
		// Scale all widgets
		const DelegateUIScaleEvent* v = static_cast<const DelegateUIScaleEvent*>(e);
		this->m_currentScale = v->percentage;
		this->scale();
	}
}

// Creates a basic brush, color doesn't matter as it will be written over
UIComponent::UIComponent() noexcept
{
	EventListener::attach<DelegateResolutionEvent>();
	EventListener::attach<DelegateUIScaleEvent>();
	this->createBrush(0xffffff, 0.5f);
	this->m_currentScale = 1.0f;
}

// Helper function to render the grid system for widget positioning.
void UIComponent::renderGridSystem()
{
	float width = static_cast<float>(Graphics::getInstance()->getScreenSize().x);
	float height = static_cast<float>(Graphics::getInstance()->getScreenSize().y);
	this->updateBrush(0x63c4cc, 0.5f);
	for (float x = 0; x < width; x += m_gridPosition.getXUnitSize())
	{
		Graphics::getInstance()->get2DRenderTarget()->DrawLine(
			D2D1::Point2F(x, 0.0f),
			D2D1::Point2F(x, height),
			m_brush.Get(),
			0.5f
		);
	}

	for (float y = 0; y < height; y += m_gridPosition.getYUnitSize())
	{
		Graphics::getInstance()->get2DRenderTarget()->DrawLine(
			D2D1::Point2F(0.0f, y),
			D2D1::Point2F(width, y),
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
