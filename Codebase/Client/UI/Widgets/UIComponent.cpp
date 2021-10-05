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
		this->m_xUnitSize = this->m_windowWidth / this->m_gridBlockAmount;
		this->m_yUnitSize = this->m_windowWidth / this->m_gridBlockAmount;
	}
}

// Creates a basic brush, color doesn't matter as it will be written over
UIComponent::UIComponent() noexcept
{
	this->createBrush(0xffffff, 0.5f);

	m_windowWidth = 0u;
	m_windowHeight = 0u;
}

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
