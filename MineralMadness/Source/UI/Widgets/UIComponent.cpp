//#include "pch.h"
#include "UIComponent.h"

void UIComponent::createBrush(UINT32 hexColor, float opacity)
{
	m_renderTarget->CreateSolidColorBrush(D2D1::ColorF(hexColor, opacity),&m_brush);
}

void UIComponent::updateBrush(UINT32 hexColor, float opacity)
{
	this->m_brush.Get()->SetColor(D2D1::ColorF(hexColor, opacity));
}

void UIComponent::beginFrame()
{
	m_renderTarget->BeginDraw();
}

void UIComponent::endFrame()
{
	m_renderTarget->EndDraw();
}

UIComponent::UIComponent() noexcept
{
	m_windowWidth = 0u;
	m_windowHeight = 0u;
	m_mouseX = 0u;
	m_mouseY = 0u;
}

UIComponent::~UIComponent()
{

}
