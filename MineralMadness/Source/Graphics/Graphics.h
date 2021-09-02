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

class Graphics
{
private:
	// --- PRIVATE VARIABLES
	static Graphics m_this;

	// DirectX Resources
	Microsoft::WRL::ComPtr<ID3D11Device> m_device;
	Microsoft::WRL::ComPtr<ID3D11DeviceContext> m_deviceContext;

	Microsoft::WRL::ComPtr<IDXGISwapChain> m_swapChain;
	Microsoft::WRL::ComPtr<ID3D11RenderTargetView> m_backbufferRTV;
	Microsoft::WRL::ComPtr<ID3D11DepthStencilView> m_depthBufferDSV;
	
	unique_ptr<CommonStates> m_commonStates;
	unique_ptr<BasicPostProcess> m_bpostProcess;

	// ImGui
	ImGuiContext* ctx = nullptr;
	bool m_imguiInitilized = false;

	HRESULT createDirect3DContext(HWND wndHandle);
	HRESULT createBackBuffer(IDXGISwapChain* swapChain);
	void createDepthBuffer(IDXGISwapChain* swapChain);

	void initImGui(HWND handle);
	void freeImGui();

public:
	// --- PUBLIC FUNCTIONS
	static Graphics* getInstance();
	static ID3D11Device* getDevice();
	static ID3D11DeviceContext* getDeviceContext();
	static bool isImGuiInitilized();

	void resize(UINT width, UINT height);

	void initilize(HWND handle);

	void clearRenderTargetAndDepthBuffer(float4 color);
	void present();

	~Graphics();
};

