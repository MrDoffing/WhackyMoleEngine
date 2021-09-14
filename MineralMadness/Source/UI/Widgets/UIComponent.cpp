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

void UIComponent::onEvent(const Event* e)
{
	EventID id = e->getID();
	if (WinResizeEvent::getEventID() == id) {
		const WinResizeEvent* v = static_cast<const WinResizeEvent*>(e);
		m_windowWidth = v->width;
		m_windowHeight = v->height;
	}
}

UIComponent::UIComponent() noexcept
{
	// From the event system we want to have:
	// - all factories and render target
	// - the current screen resolution
	// - the mouse movement
	// - possible mouse clicks
	EventListener::attach<WinResizeEvent>();
	//EventBuss::Get().AddListener(this, EventType::DelegateDXEvent);
	//EventBuss::Get().AddListener(this, EventType::DelegateResolutionEvent);
	//EventBuss::Get().AddListener(this, EventType::DelegateMouseCoordsEvent);


	// So these are things we would like to only create once,
	// They are also dependent on the swap chain, otherwise I will not get the corrent frame

	// The 2D factory
	D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, IID_PPV_ARGS(&m_2Dfactory));

	// The text factory
	DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), &m_textFactory);

	// To create the 2D rendertarget
	m_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&m_pSurface));

	D2D1_RENDER_TARGET_PROPERTIES props =
		D2D1::RenderTargetProperties(
			D2D1_RENDER_TARGET_TYPE_DEFAULT,
			D2D1::PixelFormat(DXGI_FORMAT_UNKNOWN, D2D1_ALPHA_MODE_PREMULTIPLIED)
		);

	m_2Dfactory->CreateDxgiSurfaceRenderTarget(m_pSurface.Get(), &props, &m_renderTarget);

	//----------------------------
	m_windowWidth = 0u;
	m_windowHeight = 0u;
	m_mouseX = 0u;
	m_mouseY = 0u;
}

UIComponent::~UIComponent()
{

}
