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

void UIComponent::onEvent(const Event* e)
{
	EventID id = e->getID();
	if (WinResizeEvent::getEventID() == id) 
	{
		const WinResizeEvent* v = static_cast<const WinResizeEvent*>(e);
		this->m_windowWidth = v->width;
		this->m_windowHeight = v->height;
	}
}

// Creates a basic brush, color doesn't matter as it will be written over
UIComponent::UIComponent() noexcept
{
	this->createBrush(0xffffff, 0.5f);

	m_windowWidth = 0u;
	m_windowHeight = 0u;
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
