#include "pch.h"
#include "Graphics.h"
#include "ErrorLogger.h"

Graphics Graphics::m_this;

HRESULT Graphics::createDirect3DContext(HWND wndHandle)
{
	// create a struct to hold information about the swap chain
	DXGI_SWAP_CHAIN_DESC scd;

	// clear out the struct for use
	ZeroMemory(&scd, sizeof(DXGI_SWAP_CHAIN_DESC));

	// fill the swap chain description struct
	scd.BufferCount = 1;                                    // one back buffer
	scd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;     // use 32-bit color
	scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;      // how swap chain is to be used
	scd.OutputWindow = wndHandle;                           // the window to be used
	scd.SampleDesc.Count = 1;                               // how many multisamples
	scd.Windowed = TRUE;                                    // windowed/full-screen mode

	// create a device, device context and swap chain using the information in the scd struct
	HRESULT hr = D3D11CreateDeviceAndSwapChain(NULL,
		D3D_DRIVER_TYPE_HARDWARE,
		NULL,
		NULL,
		NULL,
		NULL,
		D3D11_SDK_VERSION,
		&scd,
		m_swapChain.GetAddressOf(),
		m_device.GetAddressOf(),
		NULL,
		m_deviceContext.GetAddressOf());
	if (FAILED(hr))
		ErrorLogger::logError("(D3DGame::createDirect3DContext) Failed creating device and swapChain!", hr);

	// create resources
	createBackBuffer(m_swapChain.Get());
	createDepthBuffer(m_swapChain.Get());

	// set viewport
	m_viewport.Width = scd.BufferDesc.Width;
	m_viewport.Height = scd.BufferDesc.Height;
	m_viewport.MinDepth = 0.0f;
	m_viewport.MaxDepth = 1.0f;
	m_viewport.TopLeftX = 0;
	m_viewport.TopLeftY = 0;

	return hr;
}

HRESULT Graphics::createBackBuffer(IDXGISwapChain* swapChain)
{
	ID3D11Texture2D* backBuffer = nullptr;
	HRESULT bFlag = swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&backBuffer);
	if (FAILED(bFlag)) {
		ErrorLogger::logError("(D3DGame::createBackBuffer) Failed to get back buffer.", bFlag);
		return bFlag;
	};

	HRESULT rtFlag =
		m_device->CreateRenderTargetView(backBuffer, NULL, m_backbufferRTV.GetAddressOf());
	if (FAILED(rtFlag)) {
		ErrorLogger::logError("(D3DGame::createBackBuffer) Failed to create back buffer.", bFlag);
		return rtFlag;
	};

	if (backBuffer != nullptr)
		backBuffer->Release();
}

void Graphics::createDepthBuffer(IDXGISwapChain* swapChain)
{
	DXGI_SWAP_CHAIN_DESC scd;
	swapChain->GetDesc(&scd);

	// texture 2d
	D3D11_TEXTURE2D_DESC DeStDesc;
	DeStDesc.Width = scd.BufferDesc.Width;
	DeStDesc.Height = scd.BufferDesc.Height;
	DeStDesc.ArraySize = 1;
	DeStDesc.MipLevels = 1;
	DeStDesc.Format = DXGI_FORMAT::DXGI_FORMAT_D32_FLOAT;
	DeStDesc.Usage = D3D11_USAGE::D3D11_USAGE_DEFAULT;
	DeStDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
	DeStDesc.CPUAccessFlags = 0;
	DeStDesc.MiscFlags = 0;
	DeStDesc.SampleDesc = scd.SampleDesc; // same as swapChain
	ID3D11Texture2D* tex = 0;
	HRESULT res = m_device->CreateTexture2D(&DeStDesc, 0, &tex);
	if (FAILED(res))
		ErrorLogger::logError("(D3DGame::createDepthBuffer) Failed creating depth texture2D!", res);

	// depth stencil
	D3D11_DEPTH_STENCIL_VIEW_DESC viewDesc;
	ZeroMemory(&viewDesc, sizeof(D3D11_DEPTH_STENCIL_VIEW_DESC));
	viewDesc.Format = DXGI_FORMAT_D32_FLOAT;
	viewDesc.ViewDimension = D3D11_DSV_DIMENSION::D3D11_DSV_DIMENSION_TEXTURE2D;
	viewDesc.Flags = 0;
	viewDesc.Texture2D.MipSlice = 0;
	HRESULT hr2 = m_device->CreateDepthStencilView(tex, &viewDesc, m_depthBufferDSV.GetAddressOf());
	if (FAILED(hr2))
		ErrorLogger::logError("(D3DGame::createDepthBuffer) Failed creating depth stencil view!", hr2);

	tex->Release();
}

void Graphics::initImGui(HWND handle)
{
	IMGUI_CHECKVERSION();
	ctx = ImGui::CreateContext();
	//ImPlot::CreateContext();
	//ImGui::SetCurrentContext(ctx);
	ImGuiIO& io = ImGui::GetIO();
	ImGui_ImplWin32_Init(handle);
	ImGui_ImplDX11_Init(m_device.Get(), m_deviceContext.Get());
	ImGui::StyleColorsDark();
	m_imguiInitilized = true;
}

void Graphics::freeImGui()
{
	ImGui_ImplDX11_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext(ctx);
	//ImPlot::DestroyContext();
}

Graphics* Graphics::getInstance()
{
	return &m_this;
}

void Graphics::setFullscreen(bool state)
{
	if (m_swapChain.Get() != nullptr)
		m_swapChain->SetFullscreenState(state, nullptr);
}

ID3D11Device* Graphics::getDevice()
{
	return getInstance()->m_device.Get();
}

ID3D11DeviceContext* Graphics::getDeviceContext()
{
	return getInstance()->m_deviceContext.Get();
}

bool Graphics::SetWindowStyle_Borderless(HWND handle)
{
	LONG_PTR ret = SetWindowLongPtr(handle, GWL_STYLE, WS_POPUP | WS_VISIBLE);
	// SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED
	SetWindowPos(handle, handle, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
	ShowWindow(handle, SW_SHOW);
	return ret != 0;
}

ScreenMode Graphics::getScreenMode() const
{
	return m_screenMode;
}

XMINT2 Graphics::getScreenSize() const {
	if (m_swapChain.Get() == nullptr) {
		ErrorLogger::logError("(Graphics::getScreenSize) Tried fetching screen size with uninitialized swapchain!");
		return XMINT2();
	}

	DXGI_SWAP_CHAIN_DESC scd;
	HRESULT hr = m_swapChain->GetDesc(&scd);
	if (FAILED(hr)) {
		ErrorLogger::logError("(Graphics::getScreenSize) Failed fetching screen size in swapchain!");
		return XMINT2();
	}
	return XMINT2(scd.BufferDesc.Width, scd.BufferDesc.Height);
}

XMINT2 Graphics::getWindowSize() const {
	RECT rect;
	if (!GetWindowRect(m_handlePtr, &rect)) {
		ErrorLogger::logError("(Graphics::getWindowSize) Failed fetching window size!");
		return XMINT2();
	}
	return XMINT2(rect.right - rect.left, rect.bottom - rect.top);
}

XMINT2 Graphics::getClientSize() const {
	RECT rect;
	if (!GetClientRect(m_handlePtr, &rect)) {
		ErrorLogger::logError("(Graphics::getClientSize) Failed fetching window size!");
		return XMINT2();
	}
	return XMINT2(rect.right - rect.left, rect.bottom - rect.top);
}

bool Graphics::SetWindowStyle_Windowed(HWND handle)
{
	LONG_PTR ret =
		SetWindowLongPtr(handle, GWL_STYLE, WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE);
	SetWindowPos(
		handle, handle, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
	ShowWindow(handle, SW_SHOW);
	return ret != 0;
}

bool Graphics::isFullscreen() const
{
	if (m_swapChain.Get() == nullptr)
		return false;
	BOOL state;
	m_swapChain->GetFullscreenState(&state, nullptr);
	return state;
}

bool Graphics::IsImGuiInitilized()
{
	return getInstance()->m_imguiInitilized;
}

void Graphics::resize(UINT width, UINT height)
{
	// 1. clear the existing references to the backbuffer
	ID3D11ShaderResourceView* srvNULL[D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT] = { nullptr };
	m_deviceContext->PSSetShaderResources(0, ARRAYSIZE(srvNULL), srvNULL);
	ID3D11RenderTargetView* nullView[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT] = { nullptr };
	m_deviceContext->OMSetRenderTargets(ARRAYSIZE(nullView), nullView, nullptr);
	m_backbufferRTV.Reset();
	m_depthBufferDSV.Reset();
	m_deviceContext->Flush(); // Sends queued-up commands in the command buffer to the GPU

	// 2. Resize the existing swapchain
	DXGI_SWAP_CHAIN_DESC sc_desc;
	HRESULT hr_gd = m_swapChain->GetDesc(&sc_desc);
	if (FAILED(hr_gd))
		ErrorLogger::logError("(Graphics::resize) Failed getting swapChain description", hr_gd);

	HRESULT hr = m_swapChain->ResizeBuffers(
		2, width, height, sc_desc.BufferDesc.Format, NULL);
	if (FAILED(hr))
		ErrorLogger::logError("(Graphics::resize) Failed resizing swapchain buffers", hr);

	DXGI_MODE_DESC modeDesc = { 0 };
	modeDesc.Width = width;
	modeDesc.Height = height;
	modeDesc.Format = sc_desc.BufferDesc.Format;
	HRESULT hr_rt = m_swapChain->ResizeTarget(&modeDesc);
	if (FAILED(hr_rt))
		ErrorLogger::logError("(Graphics::resize) Failed resizing swapChain target", hr_rt);

	// 3. Get the new backbuffer texture to use as a render target
	createBackBuffer(m_swapChain.Get());

	// 4. Create a depth/stencil buffer and create the depth stencil view
	createDepthBuffer(m_swapChain.Get());

	// 5. Make sure other parts in program update with new screen sizes.
}

void Graphics::setScreenMode(HWND handle, ScreenMode mode, UINT& width, UINT& height)
{
	if (m_screenMode == mode)
		return; // no changes

	setFullscreen(false);

	RECT desktop;
	HWND hDesktop;
	switch (mode) {
	case ScreenMode::Screen_Windowed:
		SetWindowStyle_Windowed(handle);
		resize(width, height);
		break;
	case ScreenMode::Screen_Fullscreen:
		resize(width, height);
		SetWindowStyle_Windowed(handle);
		setFullscreen(true); // must resize before fullscreen(true)
		break;
	case ScreenMode::Screen_Borderless:
		SetWindowStyle_Borderless(handle);
		hDesktop = GetDesktopWindow();
		GetWindowRect(hDesktop, &desktop);
		resize(desktop.right, desktop.bottom); // use native resolution
		width = desktop.right;
		height = desktop.bottom;
		break;
	}
	m_screenMode = mode;
}

void Graphics::initilize(HWND handle)
{
	m_handlePtr = handle;

	createDirect3DContext(handle);

	initImGui(handle);

	m_commonStates = make_unique<CommonStates>(getDevice());
	m_bpostProcess = make_unique<BasicPostProcess>(getDevice());
}

void Graphics::clearRenderTargetAndDepthBuffer(float4 color)
{
	//float clearColor[] = { 0.25f, .5f, 1, 1 };
	float clearColor[] = { color.x,color.y,color.z,color.w };
	m_deviceContext->ClearRenderTargetView(m_backbufferRTV.Get(), clearColor);
	m_deviceContext->ClearDepthStencilView(m_depthBufferDSV.Get(), D3D11_CLEAR_DEPTH, 1, 0);
}

void Graphics::frame()
{
	float4 blue(130.f / 255, 182.f / 255, 201.f / 255, 1);
	float4 brown(134.f / 255, 84.f / 255, 57.f / 255, 1);
	float4 darkBrown(45.f / 255, 36.f / 255, 36.f / 255, 1);
	clearRenderTargetAndDepthBuffer(darkBrown);

	m_deviceContext->OMSetRenderTargets(1, m_backbufferRTV.GetAddressOf(), m_depthBufferDSV.Get());
	m_deviceContext->RSSetViewports(1, &m_viewport);
}

void Graphics::present()
{
	static const bool vsync = false;
	m_swapChain->Present(vsync ? 1 : 0, 0);
}

Graphics::~Graphics()
{
	freeImGui();
}
