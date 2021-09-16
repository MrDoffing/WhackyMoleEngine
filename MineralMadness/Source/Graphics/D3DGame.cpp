#include "D3DGame.h"
#include "AudioController.h"
#include "Graphics.h"
#include "ErrorLogger.h"
#include "../Utility/FbxLoader/FbxLoader.h"
#include "Geometry/MADMesh.h"
#include "PipelineState.h"

extern LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	if (ImGui_ImplWin32_WndProcHandler(hWnd, message, wParam, lParam))
		return true;

	if (Graphics::IsImGuiInitilized()) {
		ImGuiIO* io = &ImGui::GetIO();
		if (io != nullptr && !io->WantCaptureKeyboard && !io->WantCaptureMouse)
			IO::get()->handleWindowEvent(message, wParam, lParam);
	}

	switch (message)
	{
	case WM_DESTROY:
		PostQuitMessage(0);
		break;
	case WM_ACTIVATEAPP:
		WinActivateApp event;
		event.dispatch();
		break;
	}

	return DefWindowProc(hWnd, message, wParam, lParam);
}

HWND D3DGame::initWindow(HINSTANCE hInstance, UINT clientWidth, UINT clientHeight)
{
	m_clientWidth = clientWidth;
	m_clientHeight = clientHeight;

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
	bool showTopBorder = true;
	HWND handle = CreateWindow(className, m_MainWndCaption.c_str(),
		WS_OVERLAPPEDWINDOW, 0, 0, rc.right - rc.left,
		rc.bottom - rc.top, nullptr, nullptr, nullptr, nullptr);

	return handle;
}

HWND D3DGame::getHandle() const {
	return m_hMainWnd;
}

void D3DGame::initilize(HINSTANCE hInstance, UINT clientWidth, UINT clientHeight) {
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
			// start imgui frame
			ImGui_ImplDX11_NewFrame();
			ImGui_ImplWin32_NewFrame();
			ImGui::NewFrame();

			imgui_changeSettings(); // remove if in the way

			/* -- Draw -- */
			
			Graphics::getInstance()->frame(); // clear and bind render&depth target

			//Temporary fbx testing ------------------------------------------------------

			MADMesh* tempMesh = new MADMesh();
			FbxLoader loader;
			loader.loadFbx(tempMesh, "Box", "Resources/Models/TestBox1.fbx");

			//Trying to vertexBuffer-----------------------------------------------------
			D3D11_BUFFER_DESC bufferDesc;
			memset(&bufferDesc, 0, sizeof(bufferDesc));
			bufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
			bufferDesc.Usage = D3D11_USAGE_DEFAULT;
			bufferDesc.ByteWidth = sizeof(MADMesh::Vertex) * tempMesh->getMesh().size();

			D3D11_SUBRESOURCE_DATA data;
			data.pSysMem = tempMesh->getMesh().data();

			ID3D11Buffer* vertexBuffer;

			Graphics::getDevice()->CreateBuffer(&bufferDesc, &data, &vertexBuffer);
			UINT vertexSize = sizeof(MADMesh::Vertex);
			UINT vertexCount = tempMesh->getMesh().size();

			UINT size = sizeof(*vertexBuffer); //debugg info
			Graphics::getDeviceContext()->IASetVertexBuffers(0,1, &vertexBuffer, &vertexSize , 0);
			Graphics::getDeviceContext()->Draw(vertexCount, 0);

			//delete tempMesh;
			//----------------------------------------------------------------------------
			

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
	Graphics* g = Graphics::getInstance();
	EventID id = e->getID();
	if (WinResizeEvent::getEventID() == id) {
		const WinResizeEvent* v = static_cast<const WinResizeEvent*>(e);
		resizeWindow(v->width, v->height);
	}
	else if (WinModeBorderless::getEventID() == id) {
		g->setScreenMode(m_hMainWnd, ScreenMode::Screen_Borderless, m_clientWidth, m_clientHeight);
	}
	else if (WinModeWindowed::getEventID() == id) {
		g->setScreenMode(m_hMainWnd, ScreenMode::Screen_Windowed, m_clientWidth, m_clientHeight);
	}
	else if (WinModeFullscreen::getEventID() == id) {
		g->setScreenMode(m_hMainWnd, ScreenMode::Screen_Fullscreen, m_clientWidth, m_clientHeight);
	}
	else if (WinActivateApp::getEventID() == id) {
		// Alt+Tab, disables fullscreen in swapchain.
		// When the application regains focus it should enable fullscreen again
		if (g->getScreenMode() == ScreenMode::Screen_Fullscreen && !g->isFullscreen())
			g->setFullscreen(true);
	}
}

void D3DGame::imgui_changeSettings()
{
	static int winWidth = Graphics::getInstance()->getScreenSize().x, winHeight = Graphics::getInstance()->getScreenSize().y;
	if (ImGui::Begin("Window Settings")) {
		XMINT2 screenSize = Graphics::getInstance()->getScreenSize();
		XMINT2 windowSize = Graphics::getInstance()->getWindowSize();
		ImGui::Text("Screen Size: %i %i", screenSize.x, screenSize.y);
		ImGui::Text("Window Size: %i %i", windowSize.x, windowSize.y);
		ImGui::InputInt("Width", &winWidth);
		ImGui::InputInt("Height", &winHeight);
		if (ImGui::Button("Resize")) {
			WinResizeEvent event;
			event.width = winWidth;
			event.height = winHeight;
			event.dispatch();
		}
		if (ImGui::Button("Fullscreen")) {
			WinModeFullscreen event;
			event.dispatch();
		}
		if (ImGui::Button("Borderless")) {
			WinModeBorderless event;
			event.dispatch();
		}
		if (ImGui::Button("Windowed")) {
			WinModeWindowed event;
			event.dispatch();
		}
	}
	ImGui::End();
}

D3DGame::D3DGame() {
	EventListener::attach<WinResizeEvent>();
	EventListener::attach<WinModeBorderless>();
	EventListener::attach<WinModeWindowed>();
	EventListener::attach<WinModeFullscreen>();
	EventListener::attach<WinActivateApp>();
}

D3DGame::~D3DGame() {
}
