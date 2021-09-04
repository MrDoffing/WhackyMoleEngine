#pragma once
#include <iostream>
#include "Windows.h"
#include <WRL/client.h>
#include "_DX11.h"
#include "_SimpleMath.h"
#include <CommonStates.h>
#include <PostProcess.h>
#include "_ImGui.h"

using namespace std;

enum class ScreenMode { Screen_Windowed, Screen_Fullscreen, Screen_Borderless };

class Graphics
{
private:
	// --- PRIVATE VARIABLES
	static Graphics m_this;
	HWND m_handlePtr;

	// DirectX Resources
	Microsoft::WRL::ComPtr<ID3D11Device> m_device;
	Microsoft::WRL::ComPtr<ID3D11DeviceContext> m_deviceContext;

	Microsoft::WRL::ComPtr<IDXGISwapChain> m_swapChain;
	Microsoft::WRL::ComPtr<ID3D11RenderTargetView> m_backbufferRTV;
	Microsoft::WRL::ComPtr<ID3D11DepthStencilView> m_depthBufferDSV;
	D3D11_VIEWPORT m_viewport;

	unique_ptr<CommonStates> m_commonStates;
	unique_ptr<BasicPostProcess> m_bpostProcess;

	ScreenMode m_screenMode = ScreenMode::Screen_Windowed;

	// ImGui
	ImGuiContext* ctx = nullptr;
	bool m_imguiInitilized = false;

private:
	/* Private Internal Functions */
	HRESULT createDirect3DContext(HWND wndHandle);
	HRESULT createBackBuffer(IDXGISwapChain* swapChain);
	void createDepthBuffer(IDXGISwapChain* swapChain);

	void initImGui(HWND handle);
	void freeImGui();

private:
	/* Private External Functions (not used by owner) */
	friend class D3DGame; // D3DGame class may use private functions

	void initilize(HWND handle);

	// Window settings
	/* Resizes swapchain and recreates back buffer and depth buffer */
	void resize(UINT width, UINT height);
	/*  */
	void setScreenMode(HWND handle, ScreenMode mode, UINT& width, UINT& height);
	/* Returns current screen mode */
	ScreenMode getScreenMode() const;
	/* Sets swapchains fullscreen state */
	void setFullscreen(bool state);
	/* Returns swapchains fullscreen state */
	bool isFullscreen() const;
	/* Changes window to borderless style */
	bool SetWindowStyle_Borderless(HWND handle);
	/* Changes window to windowed style */
	bool SetWindowStyle_Windowed(HWND handle);

	// Rendering
	void clearRenderTargetAndDepthBuffer(float4 color);
	void frame();
	void present();

public:
	// --- PUBLIC FUNCTIONS
	static Graphics* getInstance();
	static ID3D11Device* getDevice();
	static ID3D11DeviceContext* getDeviceContext();
	static bool IsImGuiInitilized();

	/* Returns swapchain buffer width and height */
	XMINT2 getScreenSize() const;
	/* Returns window size (including menu bar) */
	XMINT2 getWindowSize() const;
	/* Return windows client width and height (windows drawing area) */
	XMINT2 getClientSize() const;

	~Graphics();
};

