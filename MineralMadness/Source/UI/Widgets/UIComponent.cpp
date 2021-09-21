#include "pch.h"
#include "UIComponent.h"

void UIComponent::createBrush(UINT32 hexColor, float opacity)
{
	HRESULT check = m_renderTarget->CreateSolidColorBrush(D2D1::ColorF(hexColor, opacity), &m_brush);
	if (FAILED(check))
	{
		ErrorLogger::logError("(UIComponent::createBrush) Failed using the renderTarget to create a brush!\n", check);
	}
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
	//EventListener::attach<WinResizeEvent>();
	//EventListener::attach<Delegate2DFactoryEvent>();
	//EventListener::attach<Delegate2DRenderTargetEvent>();

	//DelegateResourcesEvent EventTest;
	//EventTest.dispatch();

	m_renderTarget = Graphics::getInstance()->get2DRenderTarget();
	m_2Dfactory = Graphics::getInstance()->get2Dfactory();

	m_windowWidth = 0u;
	m_windowHeight = 0u;
	m_mouseX = 0u;
	m_mouseY = 0u;
}
