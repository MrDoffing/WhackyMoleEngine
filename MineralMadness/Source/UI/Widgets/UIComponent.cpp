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
	if (WinResizeEvent::getEventID() == id) 
	{
		const WinResizeEvent* v = static_cast<const WinResizeEvent*>(e);
		this->m_windowWidth = v->width;
		this->m_windowHeight = v->height;
	}
	else if (Delegate2DFactoryEvent::getEventID() == id)
	{
		const Delegate2DFactoryEvent* v = static_cast<const Delegate2DFactoryEvent*>(e);
		this->m_2Dfactory = v->m_2Dfactory;
	}
	else if (Delegate2DRenderTargetEvent::getEventID() == id)
	{
		const Delegate2DRenderTargetEvent* v = static_cast<const Delegate2DRenderTargetEvent*>(e);
		this->m_renderTarget = v->m_2DrenderTarget;
	}
}

UIComponent::UIComponent() noexcept
{
	EventListener::attach<WinResizeEvent>();
	EventListener::attach<Delegate2DFactoryEvent>();
	EventListener::attach<Delegate2DRenderTargetEvent>();

	m_windowWidth = 0u;
	m_windowHeight = 0u;
	m_mouseX = 0u;
	m_mouseY = 0u;

	this->createBrush(0xff9900, 1.0f);
}
