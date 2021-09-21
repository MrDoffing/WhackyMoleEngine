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
	this->getGraphicsResources();
	m_renderTarget->BeginDraw();
}

void UIComponent::endFrame()
{
	m_renderTarget->EndDraw();
}

void UIComponent::getGraphicsResources()
{
	m_renderTarget = Graphics::getInstance()->get2DRenderTarget();
	m_2Dfactory = Graphics::getInstance()->get2Dfactory();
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

UIComponent::UIComponent() noexcept
{
	this->getGraphicsResources();
	this->createBrush(0xffffff, 0.5f);

	m_windowWidth = 0u;
	m_windowHeight = 0u;
	m_mouseX = 0u;
	m_mouseY = 0u;
}
