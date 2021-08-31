#include "D3DGame.h"
#include "AudioController.h"
#include "IO.h"
#include "ErrorLogger.h"

extern LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	ImGui_ImplWin32_WndProcHandler(hWnd, message, wParam, lParam);
	ImGuiIO* io = &ImGui::GetIO();
	if (!io->WantCaptureKeyboard && !io->WantCaptureMouse)
		if (IO::get()->handleWindowEvent(message, wParam, lParam))
			return 0;
	
	switch (message)
	{
	case WM_DESTROY:
		PostQuitMessage(0);
		break;
	}

	return DefWindowProc(hWnd, message, wParam, lParam);
}

HWND D3DGame::InitWindow(HINSTANCE hInstance, UINT clientWidth, UINT clientHeight)
{
	WNDCLASSEX wcex = { 0 };
	wcex.cbSize = sizeof(WNDCLASSEX);
	wcex.style = CS_HREDRAW | CS_VREDRAW;
	wcex.lpfnWndProc = WndProc;
	wcex.hInstance = hInstance;
	wcex.lpszClassName = L"D3DApplication";
	if (!RegisterClassEx(&wcex))
		return false;

	RECT rc = { 0, 0, clientWidth, clientHeight };
	AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);

	HWND handle = CreateWindow(
		L"D3DApplication",
		m_MainWndCaption.c_str(),
		WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT,
		CW_USEDEFAULT,
		rc.right - rc.left,
		rc.bottom - rc.top,
		nullptr,
		nullptr,
		hInstance,
		nullptr);

	return handle;
}

HRESULT D3DGame::CreateDirect3DContext(HWND wndHandle) {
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

	if (SUCCEEDED(hr))
	{
		D3D11_TEXTURE2D_DESC DeStDesc;
		DeStDesc.Width = m_clientWidth;
		DeStDesc.Height = m_clientHeight;
		DeStDesc.ArraySize = 1;
		DeStDesc.MipLevels = 1;
		DeStDesc.Format = DXGI_FORMAT::DXGI_FORMAT_D32_FLOAT;
		DeStDesc.Usage = D3D11_USAGE::D3D11_USAGE_DEFAULT;
		DeStDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
		DeStDesc.CPUAccessFlags = 0;
		DeStDesc.MiscFlags = 0;
		DeStDesc.SampleDesc = scd.SampleDesc;//same as swapChain
		ID3D11Texture2D* tex = 0;
		m_device->CreateTexture2D(&DeStDesc, 0, &tex);
		D3D11_DEPTH_STENCIL_VIEW_DESC viewDesc;
		ZeroMemory(&viewDesc, sizeof(D3D11_DEPTH_STENCIL_VIEW_DESC));
		viewDesc.Format = DeStDesc.Format;
		viewDesc.ViewDimension = D3D11_DSV_DIMENSION::D3D11_DSV_DIMENSION_TEXTURE2D;
		viewDesc.Flags = 0;
		viewDesc.Texture2D.MipSlice = 0;
		HRESULT hr2 = m_device->CreateDepthStencilView(tex, &viewDesc, m_depthBufferDSV.GetAddressOf());

		tex->Release();

		// get the address of the back buffer
		ID3D11Texture2D* pBackBuffer = nullptr;
		m_swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (LPVOID*)&pBackBuffer);

		// use the back buffer address to create the render target
		m_device->CreateRenderTargetView(pBackBuffer, NULL, m_backbufferRTV.GetAddressOf());
		pBackBuffer->Release();

		// set the render target as the back buffer
		m_deviceContext->OMSetRenderTargets(1, m_backbufferRTV.GetAddressOf(), m_depthBufferDSV.Get());
	}
	return hr;
}

HWND D3DGame::getHandle() const {
	return m_hMainWnd;
}

ID3D11Device* D3DGame::getDevice() {
	return m_device.Get();
}
ID3D11DeviceContext* D3DGame::getDeviceContext() {
	return m_deviceContext.Get();
}
IDXGISwapChain* D3DGame::getSwapChain()
{
	return m_swapChain.Get();
}

UINT D3DGame::getClientWidth() const
{
	return m_clientWidth;
}

UINT D3DGame::getClientHeight() const
{
	return m_clientHeight;
}

HRESULT D3DGame::initilize(HINSTANCE hInstance, UINT clientWidth, UINT clientHeight) {
	m_clientWidth = clientWidth;
	m_clientHeight = clientHeight;
	m_hMainWnd = InitWindow(hInstance, clientWidth, clientHeight);
	HRESULT res = CreateDirect3DContext(m_hMainWnd);

	initImGui();

	// Singelton Init
	IO::get()->initilize(m_hMainWnd);
	ErrorLogger::initilize();

	return res;
}

int D3DGame::run()
{
	MSG msg = { 0 };

	m_timer.reset();

	while (msg.message != WM_QUIT) {
		// Handle Messages
		if (PeekMessage(&msg, 0, 0, 0, PM_REMOVE)) {
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
		// Game Loop
		m_timer.update();
		double dt = m_timer.getDt();

		AudioController::getInstance()->update(dt);
		IO::get()->update();

	}
	return (int)msg.wParam;
}

void D3DGame::initImGui() {
	IMGUI_CHECKVERSION();
	ctx = ImGui::CreateContext();
	ImPlot::CreateContext();
	ImGui::SetCurrentContext(ctx);
	ImGuiIO& io = ImGui::GetIO();
	ImGui_ImplWin32_Init(m_hMainWnd);
	ImGui_ImplDX11_Init(m_device.Get(), m_deviceContext.Get());
	ImGui::StyleColorsDark();
}
void D3DGame::freeImGui() {
	ImGui_ImplDX11_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImPlot::DestroyContext();
	ImGui::DestroyContext(ctx);
}

D3DGame::D3DGame() {
}

D3DGame::~D3DGame() {
	freeImGui();
}
