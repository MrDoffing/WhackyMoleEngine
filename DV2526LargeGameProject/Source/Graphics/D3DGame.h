#pragma once
#include <windows.h>
#include <WRL/client.h>
#include "_DX11.h"
#include "_SimpleMath.h"
#include "_ImGui.h"
#include "Timer.h"

class D3DGame
{
private:
	// --- PRIVATE VARIABLES ---
	// Window
	HINSTANCE m_hAppInst; // application instance handle
	HWND m_hMainWnd; // main window handle
	UINT m_4xMsaaQuality; // quality level of 4X MSAA
	bool mEnable4xMsaa = false;
	UINT m_clientWidth, m_clientHeight;
	std::wstring m_MainWndCaption = L"D3D11 Game";

	// DirectX Device
	Microsoft::WRL::ComPtr<ID3D11Device> m_device;
	Microsoft::WRL::ComPtr<ID3D11DeviceContext> m_deviceContext;

	Microsoft::WRL::ComPtr<IDXGISwapChain> m_swapChain;
	Microsoft::WRL::ComPtr<ID3D11RenderTargetView> m_backbufferRTV;
	Microsoft::WRL::ComPtr<ID3D11DepthStencilView> m_depthBufferDSV;

	// ImGui
	ImGuiContext* ctx = nullptr;

	Timer m_timer;

private:
	// --- PRIVATE FUNCTIONS ---

	HWND InitWindow(HINSTANCE hInstance, UINT clientWidth, UINT clientHeight);
	HRESULT CreateDirect3DContext(HWND wndHandle);

	void initImGui();
	void freeImGui();
public:
	// --- PUBLIC FUNTIONS ---
	HWND getHandle() const;
	ID3D11Device* getDevice();
	ID3D11DeviceContext* getDeviceContext();
	IDXGISwapChain* getSwapChain();

	HRESULT initilize(HINSTANCE hInstance, UINT clientWidth = 1280, UINT clientHeight = 720);

	UINT getClientWidth() const;
	UINT getClientHeight() const;

	int run();

	D3DGame();
	~D3DGame();

};

