#include "pch.h"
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

void UIComponent::onEvent(const Event* e)
{
	EventID id = e->getID();
	if (WinResizeEvent::getEventID() == id) {
		const WinResizeEvent* v = static_cast<const WinResizeEvent*>(e);
		m_windowWidth = v->width;
		m_windowHeight = v->height;
	}
}

// For now everything is being added to the UI component,
// Which means all widgets will have everything.
// This is only temporaly.
// A lot of things will be moved away from here later,
// once the manager and all widgets are in place.
UIComponent::UIComponent() noexcept
{
	//----------------------------
	m_windowWidth = 0u;
	m_windowHeight = 0u;
	m_mouseX = 0u;
	m_mouseY = 0u;
}

UIComponent::~UIComponent()
{

}
