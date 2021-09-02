#include "D3DGame.h"
#include "AudioController.h"
#include "Graphics.h"
#include "ErrorLogger.h"

extern LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	ImGui_ImplWin32_WndProcHandler(hWnd, message, wParam, lParam);
	if (Graphics::isImGuiInitilized()) {
		ImGuiIO* io = &ImGui::GetIO();
		if (io != nullptr && !io->WantCaptureKeyboard && !io->WantCaptureMouse)
			if (IO::get()->handleWindowEvent(message, wParam, lParam))
				return 0;
	}

	switch (message)
	{
	case WM_DESTROY:
		PostQuitMessage(0);
		break;
	}

	return DefWindowProc(hWnd, message, wParam, lParam);
}

HWND D3DGame::initWindow(HINSTANCE hInstance, UINT clientWidth, UINT clientHeight)
{
	LPCWSTR className = L"D3DApplication";

	// Define window style
	WNDCLASS wc = { 0 };
	wc.style = CS_OWNDC;
	wc.lpfnWndProc = WndProc;
	wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
	wc.lpszClassName = className;
	RegisterClass(&wc);

	RECT rc = { 0, 0, clientWidth, clientHeight };
	AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);

	// Create the window
	// dwStyle = WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE
	bool showTopBorder = true;
	HWND handle = CreateWindow(className, m_MainWndCaption.c_str(),
		WS_OVERLAPPEDWINDOW, 0, 0, rc.right - rc.left,
		rc.bottom - rc.top, nullptr, nullptr, nullptr, nullptr);



	//WNDCLASSEX wcex = { 0 };
	//wcex.cbSize = sizeof(WNDCLASSEX);
	//wcex.style = CS_HREDRAW | CS_VREDRAW;
	//wcex.lpfnWndProc = WndProc;
	//wcex.hInstance = hInstance;
	//wcex.lpszClassName = L"D3DApplication";
	//if (!RegisterClassEx(&wcex))
	//	ErrorLogger::logError("(D3DGame::initWindow) Failed registering window class");

	//RECT rc = { 0, 0, clientWidth, clientHeight };
	//AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);

	//HWND handle = CreateWindow(
	//	L"D3DApplication",
	//	m_MainWndCaption.c_str(),
	//	WS_OVERLAPPEDWINDOW,
	//	CW_USEDEFAULT,
	//	CW_USEDEFAULT,
	//	rc.right - rc.left,
	//	rc.bottom - rc.top,
	//	nullptr,
	//	nullptr,
	//	hInstance,
	//	nullptr);

	return handle;
}

HWND D3DGame::getHandle() const {
	return m_hMainWnd;
}

UINT D3DGame::getClientWidth() const
{
	return m_clientWidth;
}

UINT D3DGame::getClientHeight() const
{
	return m_clientHeight;
}

void D3DGame::initilize(HINSTANCE hInstance, UINT clientWidth, UINT clientHeight) {
	m_clientWidth = clientWidth;
	m_clientHeight = clientHeight;
	m_hMainWnd = initWindow(hInstance, clientWidth, clientHeight);

	// Singelton Init
	Graphics::getInstance()->initilize(m_hMainWnd);
	IO::get()->initilize(m_hMainWnd);
	ErrorLogger::initilize();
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
		else {
			m_timer.update();
			double dt = m_timer.getDt();

			AudioController::getInstance()->update(dt);
			IO::get()->update();

			/* -- Update -- */

			/* -- Draw -- */
			// start imgui frame
			ImGui_ImplDX11_NewFrame();
			ImGui_ImplWin32_NewFrame();
			ImGui::NewFrame();

			// draw
			float4 blue(130.f / 255, 182.f / 255, 201.f / 255, 1);
			float4 brown(134.f / 255, 84.f / 255, 57.f / 255, 1);
			float4 darkBrown(45.f / 255, 36.f / 255, 36.f / 255, 1);
			Graphics::getInstance()->clearRenderTargetAndDepthBuffer(darkBrown);

			// IS NOT WORKING (NOT VISIBLE)
			if (ImGui::Begin("TestWindow")) {
				ImGui::Text("Hello World!");
			}
			ImGui::End();

			// imgui assemble draw data
			ImGui::Render();
			// imgui Render Draw data
			ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
			// Present
			Graphics::getInstance()->present();
		}
	}
	return (int)msg.wParam;
}

void D3DGame::resizeWindow(UINT width, UINT height)
{
	m_clientWidth = width;
	m_clientHeight = height;

	Graphics::getInstance()->resize(width, height);
}

void D3DGame::onEvent(const Event* e)
{
	EventID id = e->getID();
	if (WinResizeEvent::getEventID() == id) {
		const WinResizeEvent* v = static_cast<const WinResizeEvent*>(e);
		resizeWindow(v->width, v->height);
	}
}

D3DGame::D3DGame() {
	EventListener::attach<WinResizeEvent>();
}

D3DGame::~D3DGame() {
}
