#include "pch.h"
#include "Graphics.h"
#include "Events.h"
#include "ErrorLogger.h"
#include "Profiler.h"
#include "GPUProfiler.h"
#include "IOHandler.h"

#define SMALLDEPTHSIZE 4

Graphics Graphics::m_this;

void Graphics::pushDebugModelListToCallStack()
{
	for (size_t iBatch = 0; iBatch < m_debugDrawModelBatches.size(); iBatch++)
		m_debugDrawModelBatches[iBatch]->draw();
}

HRESULT Graphics::createDirect3DContext(HWND wndHandle)
{
	// Set flags for the device context
	UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
	//#if defined(DEBUG) || defined(_DEBUG)
	////	flags |= D3D11_CREATE_DEVICE_DEBUG;
	//#endif

		// Create devices
	HRESULT hr = D3D11CreateDevice(nullptr,
		D3D_DRIVER_TYPE_HARDWARE,
		nullptr,
		flags,
		nullptr, 0,
		D3D11_SDK_VERSION,
		m_device.GetAddressOf(),
		nullptr,
		m_deviceContext.GetAddressOf());
	if (FAILED(hr))
		ErrorLogger::logError("(D3DGame::createDirect3DContext) Failed creating the direct3D devices!", hr);

	// use the direct3D device to create a dxdevice needed for 2D rendering
	HRESULT hr1 = m_device.As(&m_dxdevice);
	if (FAILED(hr1))
		ErrorLogger::logError("(D3DGame::createDirect3DContext) Failed creating the dxdevice!", hr1);

	// prep objects needed to create the new swapchain
	HRESULT hr2 = m_dxdevice->GetAdapter(m_adapter.GetAddressOf());
	if (FAILED(hr2))
		ErrorLogger::logError("(D3DGame::createDirect3DContext) Failed fetching the adapter from the dxdevice!", hr2);

	HRESULT hr3 = m_adapter->GetParent(__uuidof(m_factory), reinterpret_cast<void**>(m_factory.GetAddressOf()));
	if (FAILED(hr3))
		ErrorLogger::logError("(D3DGame::createDirect3DContext) Failed using adapter to create a dxfactory!", hr3);

	// clear out the struct for use
	DXGI_SWAP_CHAIN_DESC1 scd = {};

	// fill the swap chain description struct

	scd.BufferCount = 2;									// one back buffer
	scd.Format = DXGI_FORMAT_B8G8R8A8_UNORM;				// use 32-bit color
	scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;		// how swap chain is to be used
	scd.SampleDesc.Count = 1;								// how many multisamples
	scd.SwapEffect = DXGI_SWAP_EFFECT::DXGI_SWAP_EFFECT_DISCARD;
	scd.Scaling = DXGI_SCALING::DXGI_SCALING_STRETCH;
	scd.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;
	scd.Flags = DXGI_SWAP_CHAIN_FLAG::DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;

	DXGI_SWAP_CHAIN_FULLSCREEN_DESC fullscreenDesc = {};
	fullscreenDesc.Scaling = DXGI_MODE_SCALING::DXGI_MODE_SCALING_STRETCHED;
	fullscreenDesc.ScanlineOrdering = DXGI_MODE_SCANLINE_ORDER::DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED;
	fullscreenDesc.Windowed = true;

	HRESULT hr4 = m_factory->CreateSwapChainForHwnd(
		m_device.Get(),
		wndHandle,
		&scd,
		&fullscreenDesc,
		nullptr,
		m_swapChain.GetAddressOf());
	if (FAILED(hr4))
		ErrorLogger::logError("(D3DGame::createDirect3DContext) Failed creating the swap chain!", hr4);

	HRESULT hrMWA = m_factory->MakeWindowAssociation(wndHandle, DXGI_MWA_NO_ALT_ENTER); // disable ALT+ENTER
	if (FAILED(hrMWA))
		ErrorLogger::logError("(D3DGame::createDirect3DContext) Failed disabling ALT+ENTER", hrMWA);

	// create shaders
	createShaders();

	// create resources
	createBackBuffer(m_swapChain.Get());
	createDepthBuffer(m_swapChain.Get());
	createDeferredViews(m_swapChain.Get());
	createBloomResources(m_swapChain.Get());
	createDepthStencilStates();

	// create resources for 2D rendering
	if (!FAILED(createDirect2DContext()))
	{
		create2DRenderTarget(m_swapChain.Get());
	}

	// set viewport
	m_swapChain->GetDesc1(&scd);
	m_viewport.Width = (FLOAT)scd.Width;
	m_viewport.Height = (FLOAT)scd.Height;
	m_viewport.MinDepth = 0.0f;
	m_viewport.MaxDepth = 1.0f;
	m_viewport.TopLeftX = 0;
	m_viewport.TopLeftY = 0;
	return hr4;
}

HRESULT Graphics::createBackBuffer(IDXGISwapChain1* swapChain)
{
	Microsoft::WRL::ComPtr<ID3D11Texture2D> backBuffer;
	HRESULT bFlag = swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)backBuffer.ReleaseAndGetAddressOf());
	if (FAILED(bFlag))
	{
		ErrorLogger::logError("(D3DGame::createBackBuffer) Failed to get back buffer.", bFlag);
		return bFlag;
	}

	HRESULT rtFlag =
		m_device->CreateRenderTargetView(backBuffer.Get(), NULL, m_backbufferRTV.ReleaseAndGetAddressOf());
	if (FAILED(rtFlag))
	{
		ErrorLogger::logError("(D3DGame::createBackBuffer) Failed to create back buffer.", bFlag);
		return rtFlag;
	}

	return rtFlag;
}

void Graphics::createDepthBuffer(IDXGISwapChain1* swapChain)
{
	DXGI_SWAP_CHAIN_DESC1 scd;
	swapChain->GetDesc1(&scd);

	// texture 2d
	D3D11_TEXTURE2D_DESC DeStDesc;
	DeStDesc.Width = scd.Width;
	DeStDesc.Height = scd.Height;
	DeStDesc.ArraySize = 1;
	DeStDesc.MipLevels = 1;
	DeStDesc.Format = DXGI_FORMAT::DXGI_FORMAT_R24G8_TYPELESS;
	DeStDesc.Usage = D3D11_USAGE::D3D11_USAGE_DEFAULT;
	DeStDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;
	DeStDesc.CPUAccessFlags = 0;
	DeStDesc.MiscFlags = 0;
	DeStDesc.SampleDesc = scd.SampleDesc; // same as swapChain
	Microsoft::WRL::ComPtr<ID3D11Texture2D> tex;
	HRESULT res = m_device->CreateTexture2D(&DeStDesc, 0, tex.ReleaseAndGetAddressOf());
	if (FAILED(res))
		ErrorLogger::logError("(Graphics::createDepthBuffer) Failed creating depth texture2D!", res);

	// depth stencil
	D3D11_DEPTH_STENCIL_VIEW_DESC viewDesc;
	ZeroMemory(&viewDesc, sizeof(D3D11_DEPTH_STENCIL_VIEW_DESC));
	viewDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
	viewDesc.ViewDimension = D3D11_DSV_DIMENSION::D3D11_DSV_DIMENSION_TEXTURE2D;
	viewDesc.Flags = 0;
	viewDesc.Texture2D.MipSlice = 0;
	res = m_device->CreateDepthStencilView(tex.Get(), &viewDesc, m_depthBufferDSV.ReleaseAndGetAddressOf());
	if (FAILED(res))
		ErrorLogger::logError("(Graphics::createDepthBuffer) Failed creating depth stencil view!", res);

	D3D11_SHADER_RESOURCE_VIEW_DESC shaderResourceViewDesc;
	ZeroMemory(&shaderResourceViewDesc, sizeof(D3D11_SHADER_RESOURCE_VIEW_DESC));
	shaderResourceViewDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
	shaderResourceViewDesc.Format = DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
	shaderResourceViewDesc.Texture2D.MipLevels = 1;

	res = m_device->CreateShaderResourceView(tex.Get(), &shaderResourceViewDesc, m_depthBufferSRV.ReleaseAndGetAddressOf());
	if (FAILED(res))
		ErrorLogger::logError("(Graphics::createDepthBuffer) Failed creating depth shader resource view!", res);

	tex.Reset();

	// viewspace rendering depth
	Microsoft::WRL::ComPtr<ID3D11Texture2D> tex2D;
	CreateTexture2D(
		tex2D,
		DirectX::XMINT2(scd.Width, scd.Height),
		DXGI_FORMAT_R24G8_TYPELESS,
		D3D11_USAGE_DEFAULT,
		D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE,
		NULL);
	// depth stencil
	D3D11_DEPTH_STENCIL_VIEW_DESC dsvDesc_viewspace;
	ZeroMemory(&dsvDesc_viewspace, sizeof(D3D11_DEPTH_STENCIL_VIEW_DESC));
	dsvDesc_viewspace.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
	dsvDesc_viewspace.ViewDimension = D3D11_DSV_DIMENSION::D3D11_DSV_DIMENSION_TEXTURE2D;
	dsvDesc_viewspace.Flags = 0;
	dsvDesc_viewspace.Texture2D.MipSlice = 0;
	res = m_device->CreateDepthStencilView(tex2D.Get(), &dsvDesc_viewspace, m_DSV_viewspace.ReleaseAndGetAddressOf());
	if (FAILED(res))
		ErrorLogger::logError("(Graphics::createDepthBuffer) Failed creating depth stencil view (for viewspace rendering)!", res);
}

void Graphics::initImGui(HWND handle)
{
	IMGUI_CHECKVERSION();
	ctx = ImGui::CreateContext();
	ImPlot::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	ImGui_ImplWin32_Init(handle);
	ImGui_ImplDX11_Init(m_device.Get(), m_deviceContext.Get());
	ImGui::StyleColorsDark();
	ImGuiStyle* style = &ImGui::GetStyle();
	style->Colors[ImGuiCol_Text] = ImVec4(0.80f, 0.80f, 0.83f, 1.00f);
	style->Colors[ImGuiCol_TextDisabled] = ImVec4(0.24f, 0.23f, 0.29f, 1.00f);
	style->Colors[ImGuiCol_WindowBg] = ImVec4(0.06f, 0.05f, 0.07f, 1.00f);
	style->Colors[ImGuiCol_PopupBg] = ImVec4(0.07f, 0.07f, 0.09f, 1.00f);
	style->Colors[ImGuiCol_Border] = ImVec4(0.80f, 0.80f, 0.83f, 0.88f);
	style->Colors[ImGuiCol_BorderShadow] = ImVec4(0.92f, 0.91f, 0.88f, 0.00f);
	style->Colors[ImGuiCol_FrameBg] = ImVec4(0.10f, 0.09f, 0.12f, 1.00f);
	style->Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.24f, 0.23f, 0.29f, 1.00f);
	style->Colors[ImGuiCol_FrameBgActive] = ImVec4(0.56f, 0.56f, 0.58f, 1.00f);
	style->Colors[ImGuiCol_TitleBg] = ImVec4(0.10f, 0.09f, 0.12f, 1.00f);
	style->Colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.10f, 0.09f, 0.12f, 1.00f);
	style->Colors[ImGuiCol_TitleBgActive] = ImVec4(0.07f, 0.07f, 0.09f, 1.00f);
	style->Colors[ImGuiCol_MenuBarBg] = ImVec4(0.10f, 0.09f, 0.12f, 1.00f);
	style->Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.10f, 0.09f, 0.12f, 1.00f);
	style->Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.80f, 0.80f, 0.83f, 0.31f);
	style->Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.56f, 0.56f, 0.58f, 1.00f);
	style->Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.06f, 0.05f, 0.07f, 1.00f);
	style->Colors[ImGuiCol_CheckMark] = ImVec4(0.80f, 0.80f, 0.83f, 0.31f);
	style->Colors[ImGuiCol_SliderGrab] = ImVec4(0.80f, 0.80f, 0.83f, 0.31f);
	style->Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.06f, 0.05f, 0.07f, 1.00f);
	style->Colors[ImGuiCol_Button] = ImVec4(0.10f, 0.09f, 0.12f, 1.00f);
	style->Colors[ImGuiCol_ButtonHovered] = ImVec4(0.24f, 0.23f, 0.29f, 1.00f);
	style->Colors[ImGuiCol_ButtonActive] = ImVec4(0.56f, 0.56f, 0.58f, 1.00f);
	//style->Colors[ImGuiCol_Header] = ImVec4(0.10f, 0.09f, 0.12f, 1.00f);
	style->Colors[ImGuiCol_Header] = ImVec4(0.25f, 0.25f, 0.28f, 1.00f);
	style->Colors[ImGuiCol_HeaderHovered] = ImVec4(0.56f, 0.56f, 0.58f, 1.00f);
	style->Colors[ImGuiCol_HeaderActive] = ImVec4(0.06f, 0.05f, 0.07f, 1.00f);
	style->Colors[ImGuiCol_ResizeGrip] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
	style->Colors[ImGuiCol_ResizeGripHovered] = ImVec4(0.56f, 0.56f, 0.58f, 1.00f);
	style->Colors[ImGuiCol_ResizeGripActive] = ImVec4(0.06f, 0.05f, 0.07f, 1.00f);
	style->Colors[ImGuiCol_PlotLines] = ImVec4(0.40f, 0.39f, 0.38f, 0.63f);
	style->Colors[ImGuiCol_PlotLinesHovered] = ImVec4(0.25f, 1.00f, 0.00f, 1.00f);
	style->Colors[ImGuiCol_PlotHistogram] = ImVec4(0.40f, 0.39f, 0.38f, 0.63f);
	style->Colors[ImGuiCol_PlotHistogramHovered] = ImVec4(0.25f, 1.00f, 0.00f, 1.00f);
	style->Colors[ImGuiCol_TextSelectedBg] = ImVec4(0.25f, 1.00f, 0.00f, 0.43f);
	style->Colors[ImGuiCol_ModalWindowDarkening] = ImVec4(1.00f, 0.98f, 0.95f, 0.73f);

	m_imguiInitilized = true;
}

void Graphics::freeImGui()
{
	ImGui_ImplDX11_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext(ctx);
	ImPlot::DestroyContext();
}

void Graphics::setupLightRendering()
{
	Profiler::start("Calc lights screen rectangles");
	Camera::ProjectionProperties camProp = getActiveCamera().projectionProperties();
	float4x4 viewMat = getActiveCamera().getViewMatrix();
	float4x4 projectionMat = getActiveCamera().getProjectionMatrix();

	// Pointlight
	m_pointlights_screenRect.clear();
	m_pointlights_screenRect.reserve(m_pointLights.size());
	for (size_t i = 0; i < m_pointLights.size(); i++)
	{
		// set light UVRect
		float4 lightUVRect = m_pointLights[i]->m_data.calcScreenUVRect(viewMat, projectionMat, camProp.m_nearPlane);
		m_pointlights_screenRect.push_back(lightUVRect);
	}

	// Spotlight
	m_spotlights_screenRect.clear();
	m_spotlights_screenRect.reserve(m_spotlights.size());
	for (size_t i = 0; i < m_spotlights.size(); i++)
	{
		// set light UVRect
		float4 lightUVRect = m_spotlights[i]->m_data.calcScreenUVRect(viewMat, projectionMat, camProp.m_nearPlane);
		m_spotlights_screenRect.push_back(lightUVRect);
	}
	Profiler::stop();

	// Collect texture cookies
	m_spotlight_cookieCollection.clear();
	for (size_t iLight = 0; iLight < m_spotlights.size(); iLight++)
	{
		if (m_spotlights[iLight]->m_srv_lightCookie.Get() != nullptr)
		{
			// find
			bool found = false;
			for (size_t iTexture = 0; iTexture < m_spotlight_cookieCollection.size(); iTexture++)
			{
				if (m_spotlights[iLight]->m_srv_lightCookie.Get() == m_spotlight_cookieCollection[iTexture].Get()) {
					// found
					found = true;
					break;
				}
			}
			if (!found)
				m_spotlight_cookieCollection.push_back(m_spotlights[iLight]->m_srv_lightCookie);
		}
	}
}

void Graphics::drawDeferredAmbient()
{
	// Bind BackBuffer, DepthBuffer and viewport
	Graphics3D::OMSetRenderTargets(1, m_deferredRTVs[DeferredResource::Deferred_Summarise].GetAddressOf(), m_depthBufferDSV.Get());
	Graphics3D::RSSetViewports(1, &m_viewport);

	// Bind States
	float blendFactor[4] = { 0 };
	Graphics3D::OMSetBlendState(m_commonStates->Opaque(), blendFactor, 0xffffffff);
	Graphics3D::OMSetDepthStencilState(m_DSS_DepthNoneAndStencilRead.Get(), 1);
	Graphics3D::RSSetState(m_commonStates->CullCounterClockwise());

	// Bind Shader
	m_shader_deferredAmbient.bindShadersAndLayout();

	// Bind Deferred Views
	Graphics3D::PSSetShaderResources(0, 1, m_deferredSRVs[DeferredResource::Deferred_Albedo].GetAddressOf());
	Graphics3D::PSSetShaderResources(1, 1, m_deferredSRVs[DeferredResource::Deferred_AmbientOcclusionBlurred].GetAddressOf());
	Graphics3D::PSSetShaderResources(2, 1, m_deferredSRVs[DeferredResource::Deferred_Emission].GetAddressOf());
	Graphics3D::PSSetShaderResources(3, 1, m_deferredSRVs[DeferredResource::Deferred_ViewPosition].GetAddressOf());

	// Bind Vertex Data
	m_vbuffer_quad.bind(0);
	Graphics3D::IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// Bind Constant Buffers
	m_cbuffer_screenCoords.set(float4(0, 0, 1, 1));
	m_cbuffer_screenCoords.updateBuffer();
	m_cbuffer_screenCoords.bindVS(0);
	m_cbuffer_screenSize.bindPS(0);
	Graphics3D::PSSetConstantBuffers(1, 1, m_cameras[m_activeCamera].getConstantBuffer_CameraProperties().GetAddressOf());
	m_cbuffer_ambient.bindPS(2); // ambient
	m_cbuffer_volymetricLightSettings.bindPS(3);

	// Set Sampler
	ID3D11SamplerState* samplers[] = { m_commonStates->PointClamp() };
	Graphics3D::PSSetSamplers(0, 1, samplers);

	// Draw
	Graphics3D::Draw(6, 0);
}

void Graphics::drawDeferredPointLights()
{
	// Bind BackBuffer, DepthBuffer and viewport
	Graphics3D::OMSetRenderTargets(1, m_deferredRTVs[DeferredResource::Deferred_Summarise].GetAddressOf(), m_depthBufferDSV.Get());
	Graphics3D::RSSetViewports(1, &m_viewport);

	// Bind States
	float blendFactor[4] = { 0 };
	Graphics3D::OMSetBlendState(m_commonStates->Additive(), blendFactor, 0xffffffff);
	Graphics3D::OMSetDepthStencilState(m_DSS_DepthNoneAndStencilRead.Get(), 1);
	Graphics3D::RSSetState(m_commonStates->CullCounterClockwise());

	// Bind Shader
	m_shader_deferredPointLight.bindShadersAndLayout();

	// Bind Deferred Views
	ID3D11ShaderResourceView* srvs[DeferredResource::NrOfDeferredViews] = { nullptr };
	for (size_t i = 0; i < DeferredResource::NrOfDeferredViews; i++)
		srvs[i] = m_deferredSRVs[i].Get();
	Graphics3D::PSSetShaderResources(0, DeferredResource::NrOfDeferredViews, srvs);

	// Bind Vertex Data
	m_vbuffer_quad.bind(0);
	Graphics3D::IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// Bind Constant Buffers
	m_cbuffer_screenCoords.set(float4(0, 0, 1, 1));
	m_cbuffer_screenCoords.updateBuffer();
	m_cbuffer_screenCoords.bindVS(0);
	m_cbuffer_screenSize.bindPS(0);
	m_cbuffer_lightBatch.bindPS(2); // light
	m_cbuffer_volymetricLightSettings.bindPS(3);

	// Set Sampler
	ID3D11SamplerState* samplers[] = { m_commonStates->PointClamp() };
	Graphics3D::PSSetSamplers(0, 1, samplers);

	// Draw light passes
	Profiler::start("LightPasses");
	float4x4 viewMat = getActiveCamera().getViewMatrix();
	for (size_t x = 0; x < m_lightRectPasses.size(); x++)
	{
		for (size_t y = 0; y < m_lightRectPasses[x].size(); y++)
		{
			float4 uvRect = m_lightRectPasses[x][y];
			m_cbuffer_screenCoords.set(uvRect);
			m_cbuffer_screenCoords.updateBuffer();

			m_cbuffer_lightBatch.m_lightCount = 0; // reset lightBatch

			for (size_t i = 0; i < m_pointlights_screenRect.size(); i++)
			{
				float4 lightUVRect = m_pointlights_screenRect[i];
				// check intersection
				if (lightUVRect.x < uvRect.z && lightUVRect.y < uvRect.w && lightUVRect.z > uvRect.x && lightUVRect.w > uvRect.y)
				{
					// Transform light to view space
					PointLightBufferData data = m_pointLights[i]->m_data;
					data.m_position = float3::Transform(data.m_position, viewMat);
					// draw light
					m_cbuffer_lightBatch.m_lights[m_cbuffer_lightBatch.m_lightCount] = data;
					m_cbuffer_lightBatch.m_lightCount++;
				}
				// if batch is full or if last light
				if (m_cbuffer_lightBatch.m_lightCount == LIGHTBATCH_COUNT || i == m_pointLights.size() - 1)
				{
					// update lightbatch buffer
					m_cbuffer_lightBatch.updateBuffer();
					// Draw
					Graphics3D::Draw(6, 0);

					// reset light batch
					m_cbuffer_lightBatch.m_lightCount = 0;
				}
			}
		}
	}
	Profiler::stop();
}

void Graphics::drawDeferredPointLights_volumetric()
{
	// Bind BackBuffer, DepthBuffer and viewport
	Graphics3D::OMSetRenderTargets(1, m_deferredRTVs[DeferredResource::Deferred_VolumetricLight].GetAddressOf(), m_depthBufferDSV.Get());
	D3D11_TEXTURE2D_DESC tex2D_desc = Graphics3D::getTexture2DDescription(m_deferredRTVs[DeferredResource::Deferred_VolumetricLight]);
	D3D11_VIEWPORT viewport;
	viewport.Width = (FLOAT)tex2D_desc.Width;
	viewport.Height = (FLOAT)tex2D_desc.Height;
	viewport.MinDepth = 0.0f;
	viewport.MaxDepth = 1.0f;
	viewport.TopLeftX = 0;
	viewport.TopLeftY = 0;
	Graphics3D::RSSetViewports(1, &viewport);

	// Bind States
	float blendFactor[4] = { 0 };
	Graphics3D::OMSetBlendState(m_commonStates->Additive(), blendFactor, 0xffffffff);
	Graphics3D::OMSetDepthStencilState(m_commonStates->DepthNone(), 1);
	Graphics3D::RSSetState(m_commonStates->CullCounterClockwise());

	// Bind Shader
	m_shader_deferredPointLight_volumetric.bindShadersAndLayout();

	// Bind Deferred Views
	Graphics3D::PSSetShaderResources(0, 1, m_deferredSRVs[DeferredResource::Deferred_ViewPosition].GetAddressOf());

	// Bind Vertex Data
	m_vbuffer_quad.bind(0);
	Graphics3D::IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// Bind Constant Buffers
	m_cbuffer_screenCoords.set(float4(0, 0, 1, 1));
	m_cbuffer_screenCoords.updateBuffer();
	m_cbuffer_screenCoords.bindVS(0);
	m_cbuffer_targetSize.set(float4((float)tex2D_desc.Width, (float)tex2D_desc.Height, 0, 0));
	m_cbuffer_targetSize.updateBuffer();
	m_cbuffer_targetSize.bindPS(0);
	m_cbuffer_lightBatch.bindPS(2); // light
	m_cbuffer_volymetricLightSettings.bindPS(3);
	Graphics3D::PSSetConstantBuffers(4, 1, getActiveCamera().getConstantBuffer_CameraProjectionProperties().GetAddressOf());

	// Set Sampler
	ID3D11SamplerState* samplers[] = { m_commonStates->PointClamp() };
	Graphics3D::PSSetSamplers(0, 1, samplers);

	// Draw light passes
	float4x4 viewMat = getActiveCamera().getViewMatrix();

	for (size_t x = 0; x < m_lightRectPasses.size(); x++)
	{
		for (size_t y = 0; y < m_lightRectPasses[x].size(); y++)
		{
			float4 uvRect = m_lightRectPasses[x][y];
			m_cbuffer_screenCoords.set(uvRect);
			m_cbuffer_screenCoords.updateBuffer();

			m_cbuffer_lightBatch.m_lightCount = 0; // reset lightBatch

			for (size_t i = 0; i < m_pointlights_screenRect.size(); i++)
			{
				float4 lightUVRect = m_pointlights_screenRect[i];
				// check intersection
				if (lightUVRect.x < uvRect.z && lightUVRect.y < uvRect.w && lightUVRect.z > uvRect.x && lightUVRect.w > uvRect.y)
				{
					// Transform light to view space
					PointLightBufferData data = m_pointLights[i]->m_data;
					data.m_position = float3::Transform(data.m_position, viewMat);
					// draw light
					m_cbuffer_lightBatch.m_lights[m_cbuffer_lightBatch.m_lightCount] = data;
					m_cbuffer_lightBatch.m_lightCount++;
				}
				// if batch is full or if last light
				if (m_cbuffer_lightBatch.m_lightCount == LIGHTBATCH_COUNT || i == m_pointLights.size() - 1)
				{
					// update lightbatch buffer
					m_cbuffer_lightBatch.updateBuffer();
					// Draw
					Graphics3D::Draw(6, 0);

					// reset light batch
					m_cbuffer_lightBatch.m_lightCount = 0;
				}
			}
		}
	}
}

void Graphics::drawDeferredVolumetricBlurring()
{
	// Bind BackBuffer, DepthBuffer and viewport
	Graphics3D::OMSetRenderTargets(1, m_deferredRTVs[DeferredResource::Deferred_VolumetricLightBlurred].GetAddressOf(), m_depthBufferDSV.Get());
	Graphics3D::RSSetViewports(1, &m_viewport);

	// Bind States
	float blendFactor[4] = { 0 };
	Graphics3D::OMSetBlendState(m_commonStates->Opaque(), blendFactor, 0xffffffff);
	Graphics3D::OMSetDepthStencilState(m_commonStates->DepthNone(), 1);
	Graphics3D::RSSetState(m_commonStates->CullCounterClockwise());

	// Bind Shader
	m_shader_deferred_volumetricBlurring.bindShadersAndLayout();

	// Bind Deferred Views
	Graphics3D::PSSetShaderResources(0, 1, m_deferredSRVs[DeferredResource::Deferred_VolumetricLight].GetAddressOf());
	Graphics3D::PSSetShaderResources(1, 1, m_deferredSRVs[DeferredResource::Deferred_ViewPosition].GetAddressOf());
	Graphics3D::PSSetShaderResources(2, 1, m_deferredSRVs[DeferredResource::Deferred_VolumetricLightDepth].GetAddressOf());

	// Bind Vertex Data
	m_vbuffer_quad.bind(0);
	Graphics3D::IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// Bind Constant Buffers
	m_cbuffer_screenCoords.set(float4(0, 0, 1, 1));
	m_cbuffer_screenCoords.updateBuffer();
	m_cbuffer_screenCoords.bindVS(0);
	m_cbuffer_screenSize.bindPS(0);
	// Set Sampler
	ID3D11SamplerState* samplers[] = { m_commonStates->PointClamp() };
	Graphics3D::PSSetSamplers(0, 1, samplers);

	// Draw
	Graphics3D::Draw(6, 0);
}

void Graphics::drawDeferredVolumetricDepth()
{
	// Bind BackBuffer, DepthBuffer and viewport
	Graphics3D::OMSetRenderTargets(1, m_deferredRTVs[DeferredResource::Deferred_VolumetricLightDepth].GetAddressOf(), m_depthBufferDSV.Get());
	D3D11_TEXTURE2D_DESC tex2D_desc = Graphics3D::getTexture2DDescription(m_deferredRTVs[DeferredResource::Deferred_VolumetricLightDepth]);
	D3D11_VIEWPORT viewport;
	viewport.Width = (FLOAT)tex2D_desc.Width;
	viewport.Height = (FLOAT)tex2D_desc.Height;
	viewport.MinDepth = 0.0f;
	viewport.MaxDepth = 1.0f;
	viewport.TopLeftX = 0;
	viewport.TopLeftY = 0;
	Graphics3D::RSSetViewports(1, &viewport);

	// Bind States
	float blendFactor[4] = { 0 };
	Graphics3D::OMSetBlendState(m_commonStates->Opaque(), blendFactor, 0xffffffff);
	Graphics3D::OMSetDepthStencilState(m_commonStates->DepthNone(), 1);
	Graphics3D::RSSetState(m_commonStates->CullCounterClockwise());

	// Bind Shader
	m_shader_deferred_volumetricDepth.bindShadersAndLayout();

	// Bind Deferred Views
	Graphics3D::PSSetShaderResources(1, 1, m_deferredSRVs[DeferredResource::Deferred_ViewPosition].GetAddressOf());

	// Bind Vertex Data
	m_vbuffer_quad.bind(0);
	Graphics3D::IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// Bind Constant Buffers
	m_cbuffer_screenCoords.set(float4(0, 0, 1, 1));
	m_cbuffer_screenCoords.updateBuffer();
	m_cbuffer_screenCoords.bindVS(0);
	m_cbuffer_targetSize.set(float4((float)tex2D_desc.Width, (float)tex2D_desc.Height, 0, 0));
	m_cbuffer_targetSize.updateBuffer();
	m_cbuffer_targetSize.bindPS(0);

	// Set Sampler
	ID3D11SamplerState* samplers[] = { m_commonStates->PointClamp() };
	Graphics3D::PSSetSamplers(0, 1, samplers);

	// Draw
	Graphics3D::Draw(6, 0);
}

void Graphics::drawDeferredSpotlights()
{
	// Draw spotlights with cookies
	Profiler::start("Batch Cookie");
	drawSpotlights_batch_cookie();
	Profiler::stop();
	Profiler::start("ShadowMap Cookie");
	drawSpotlights_shadowMap_cookie();
	Profiler::stop();

	// Draw spotlights (Batch)
	Profiler::start("Batch");
	drawSpotlights_batch();
	Profiler::stop();
	Profiler::start("ShadowMap");
	drawSpotlights_shadowMap();
	Profiler::stop();
}

void Graphics::drawDeferredVolumetricFog()
{
	if (m_drawVolymetricLight)
	{
		// draw pointlight fog
		GPUProfiler::start("Volumetric Fog - Pointlight");
		drawDeferredPointLights_volumetric();
		GPUProfiler::stop("Volumetric Fog - Pointlight");

		GPUProfiler::start("Volumetric Fog - Spotlight");
		drawSpotlights_batch_volymetric();
		GPUProfiler::stop("Volumetric Fog - Spotlight");
		GPUProfiler::start("Volumetric Fog - Spotlight (ShadowMapping)");
		if (m_useShadowMapping)
			drawSpotlights_shadowMap_volymetric();
		GPUProfiler::stop("Volumetric Fog - Spotlight (ShadowMapping)");

		// refine edges
		GPUProfiler::start("Volumetric Fog - Edge Blurring");
		drawDeferredVolumetricDepth();
		drawDeferredVolumetricBlurring();
		GPUProfiler::stop("Volumetric Fog - Edge Blurring");

		// draw to backbuffer
		drawViewOnRenderTarget_Additive(m_deferredSRVs[DeferredResource::Deferred_VolumetricLightBlurred], m_deferredRTVs[DeferredResource::Deferred_Summarise]);
	}
}

void Graphics::drawDeferredPointLightHeatmap()
{
	// Bind BackBuffer, DepthBuffer and viewport
	Graphics3D::OMSetRenderTargets(1, m_deferredRTVs[DeferredResource::Deferred_Summarise].GetAddressOf(), m_depthBufferDSV.Get());
	Graphics3D::RSSetViewports(1, &m_viewport);

	// Bind States
	float blendFactor[4] = { 0 };
	Graphics3D::OMSetBlendState(m_commonStates->Additive(), blendFactor, 0xffffffff);
	Graphics3D::OMSetDepthStencilState(m_commonStates->DepthNone(), 1);
	Graphics3D::RSSetState(m_commonStates->CullCounterClockwise());

	// Bind Shader
	m_shader_pasteColor.bindShadersAndLayout();

	// Bind Vertex Data
	m_vbuffer_quad.bind(0);
	Graphics3D::IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// Bind Constant Buffers
	m_cbuffer_screenCoords.set(float4(0, 0, 1, 1));
	m_cbuffer_screenCoords.updateBuffer();
	m_cbuffer_screenCoords.bindVS(0);
	m_cbuffer_color.bindPS(0);

	// setup camera variables
	Camera::ProjectionProperties camProp = getActiveCamera().projectionProperties();
	float4x4 viewMat = getActiveCamera().getViewMatrix();
	float4x4 projectionMat = getActiveCamera().getProjectionMatrix();

	// calc light UVRect
	std::vector<float4> lightRects;
	lightRects.reserve(m_pointLights.size());
	for (size_t i = 0; i < m_pointLights.size(); i++)
	{
		// set light UVRect
		float4 lightUVRect = m_pointLights[i]->m_data.calcScreenUVRect(viewMat, projectionMat, camProp.m_nearPlane);
		lightRects.push_back(lightUVRect);
	}
	// draw heatmap
	for (size_t x = 0; x < m_lightRectPasses.size(); x++)
	{
		for (size_t y = 0; y < m_lightRectPasses[x].size(); y++)
		{
			float4 uvRect = m_lightRectPasses[x][y];
			m_cbuffer_screenCoords.set(uvRect);
			m_cbuffer_screenCoords.updateBuffer();

			size_t count = 0;
			for (size_t i = 0; i < lightRects.size(); i++)
			{
				float4 lightUVRect = lightRects[i];
				// check intersection
				if (lightUVRect.x < uvRect.z && lightUVRect.y < uvRect.w && lightUVRect.z > uvRect.x && lightUVRect.w > uvRect.y) {
					// increment
					count++;
				}
			}
			float factor = (float)count / lightRects.size();
			m_cbuffer_color.set(float4(factor, 0, 0, 1));
			m_cbuffer_color.updateBuffer();

			// Draw
			Graphics3D::Draw(6, 0);
		}
	}
}

void Graphics::drawDeferredSpotlightHeatmap()
{
	// Bind BackBuffer, DepthBuffer and viewport
	Graphics3D::OMSetRenderTargets(1, m_deferredRTVs[DeferredResource::Deferred_Summarise].GetAddressOf(), m_depthBufferDSV.Get());
	Graphics3D::RSSetViewports(1, &m_viewport);

	// Bind States
	float blendFactor[4] = { 0 };
	Graphics3D::OMSetBlendState(m_commonStates->Additive(), blendFactor, 0xffffffff);
	Graphics3D::OMSetDepthStencilState(m_commonStates->DepthNone(), 1);
	Graphics3D::RSSetState(m_commonStates->CullCounterClockwise());

	// Bind Shader
	m_shader_pasteColor.bindShadersAndLayout();

	// Bind Vertex Data
	m_vbuffer_quad.bind(0);
	Graphics3D::IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// Bind Constant Buffers
	m_cbuffer_screenCoords.set(float4(0, 0, 1, 1));
	m_cbuffer_screenCoords.updateBuffer();
	m_cbuffer_screenCoords.bindVS(0);
	m_cbuffer_color.bindPS(0);

	// setup camera variables
	Camera::ProjectionProperties camProp = getActiveCamera().projectionProperties();
	float4x4 viewMat = getActiveCamera().getViewMatrix();
	float4x4 projectionMat = getActiveCamera().getProjectionMatrix();

	// calc light UVRect
	std::vector<float4> lightRects;
	lightRects.reserve(m_spotlights.size());
	for (size_t i = 0; i < m_spotlights.size(); i++)
	{
		// set light UVRect
		float4 lightUVRect = m_spotlights[i]->m_data.calcScreenUVRect(viewMat, projectionMat, camProp.m_nearPlane);
		lightRects.push_back(lightUVRect);
	}
	// draw heatmap
	for (size_t x = 0; x < m_lightRectPasses.size(); x++)
	{
		for (size_t y = 0; y < m_lightRectPasses[x].size(); y++)
		{
			float4 uvRect = m_lightRectPasses[x][y];
			m_cbuffer_screenCoords.set(uvRect);
			m_cbuffer_screenCoords.updateBuffer();

			size_t count = 0;
			for (size_t i = 0; i < lightRects.size(); i++)
			{
				float4 lightUVRect = lightRects[i];
				// check intersection
				if (lightUVRect.x < uvRect.z && lightUVRect.y < uvRect.w && lightUVRect.z > uvRect.x && lightUVRect.w > uvRect.y) {
					// increment
					count++;
				}
			}
			float factor = (float)count / lightRects.size();
			m_cbuffer_color.set(float4(factor, 0, 0, 1));
			m_cbuffer_color.updateBuffer();

			// Draw
			Graphics3D::Draw(6, 0);
		}
	}
}

void Graphics::bindBackAndDepthBuffer()
{
	Graphics3D::OMSetRenderTargets(1, m_backbufferRTV.GetAddressOf(), m_depthBufferDSV.Get());
	Graphics3D::RSSetViewports(1, &m_viewport);
}

void Graphics::updateResources(double dt)
{
	// update shaders
	if (ShaderSet::updateRepositories(dt))
		m_updatePipelineStates = true;
	for (size_t i = 0; i < PipelineStateIdentifier::NrOfStates; i++)
		if (m_shaderCollection->updateResources(dt))
			m_updatePipelineStates = true;
	m_shader_deferredReflections.updateResources(dt);
	m_shader_deferredAmbient.updateResources(dt);
	m_shader_deferredPointLight.updateResources(dt);
	m_shader_deferredSpotlight.updateResources(dt);
	m_shader_deferredCookieSpotlight.updateResources(dt);
	m_shader_deferredCookieSpotlight_shadowMap.updateResources(dt);
	m_shader_deferredSpotlight_shadowMap.updateResources(dt);
	m_shader_deferredSpotlight_volymetricLight.updateResources(dt);
	m_shader_deferredSpotlight_volymetricLight_shadowMap.updateResources(dt);
	m_shader_pasteSRV.updateResources(dt);
	m_shader_pasteColor.updateResources(dt);
	m_shader_FXAA.updateResources(dt);
	m_shader_gammaCorrection.updateResources(dt);
	m_shader_glowHorizontal.updateResources(dt);
	m_shader_glowVertical.updateResources(dt);
	m_shader_shadow.updateResources(dt);

	// update active camera
	m_cameras[m_activeCamera].update(dt);

	// Recreate pipeline states if necessary
	if (m_updatePipelineStates)
	{
		m_updatePipelineStates = false;
		updatePipelineStates();
	}
}

Graphics* Graphics::getInstance()
{
	return &m_this;
}

void Graphics::setFullscreen(bool state)
{
	if (m_swapChain.Get() != nullptr)
	{
		HRESULT hr = m_swapChain->SetFullscreenState(state, nullptr);
		if (FAILED(hr))
			ErrorLogger::logWarning(std::string("(Graphics::setFullscreen) Failed switching fullscreen state to ") + (state ? "true" : "false"), hr);
	}
}

ID3D11Device* Graphics::getDevice()
{
	return getInstance()->m_device.Get();
}

void Graphics::lockDC()
{
	getInstance()->m_mtx_deviceContext.lock();
	getInstance()->m_DCLocked = true;
}

void Graphics::unlockDC()
{
	getInstance()->m_DCLocked = false;
	getInstance()->m_mtx_deviceContext.unlock();
}

ID3D11DeviceContext* Graphics::getDeviceContext()
{
	if (getInstance()->m_DCLocked == false)
		ErrorLogger::logWarning("(Graphics::getDeviceContext) Device Context isn't mutex locked! (Not thread safe)");
	return getInstance()->m_deviceContext.Get();
}

ID2D1DeviceContext6* Graphics::get2DdeviceContext()
{
	if (getInstance()->m_DCLocked == false)
		ErrorLogger::logWarning("(Graphics::get2DdeviceContext) 2D Device Context isn't mutex locked! (Not thread safe)");
	return getInstance()->m_2DdeviceContext.Get();
}

ID2D1Factory* Graphics::get2Dfactory()
{
	if (getInstance()->m_DCLocked == false)
		ErrorLogger::logWarning("(Graphics::get2Dfactory) Factory isn't mutex locked! (Not thread safe)");
	return getInstance()->m_2Dfactory.Get();
}

bool Graphics::SetWindowStyle_Borderless(HWND handle)
{
	LONG_PTR ret = SetWindowLongPtr(handle, GWL_STYLE, WS_POPUP | WS_VISIBLE);
	if (!SetWindowPos(handle, NULL, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED)) {
		// error
		DWORD er = GetLastError();
		ErrorLogger::logError("(Graphics::SetWindowStyle_Borderless) Failed changing window settings. Error Code: " + std::to_string(er));
	}
	return ret != 0;
}

ScreenMode Graphics::getScreenMode() const
{
	return m_screenMode;
}

void Graphics::createDeferredViews(IDXGISwapChain1* swapChain)
{
	DXGI_SWAP_CHAIN_DESC1 scd;
	swapChain->GetDesc1(&scd);

	DXGI_FORMAT formats[DeferredResource::NrOfDeferredViews] = {
		DXGI_FORMAT_R8G8B8A8_UNORM, // Albedo
		DXGI_FORMAT_R16G16B16A16_SNORM, // Normal
		DXGI_FORMAT_R8_UNORM, // Roughness
		DXGI_FORMAT_R8_UNORM, // Metallicness
		DXGI_FORMAT_R16G16B16A16_FLOAT, // Emission
		DXGI_FORMAT_R16G16B16A16_FLOAT, // ViewPosition
		DXGI_FORMAT_R8G8B8A8_UNORM, // Refraction
		DXGI_FORMAT_R32G32B32A32_FLOAT, // Reflections
		DXGI_FORMAT_R32G32B32A32_FLOAT, // WorldPosition
		DXGI_FORMAT_R32G32B32A32_FLOAT, // WorldNormal
		DXGI_FORMAT_R8_UNORM, // AmbientOcclusionBlurred
		DXGI_FORMAT_R8_UNORM, // AmbientOcclusion
		DXGI_FORMAT_R16G16B16A16_FLOAT, // Glow Horizontal
		DXGI_FORMAT_R16G16B16A16_FLOAT, // Glow Vertical
		DXGI_FORMAT_R32_FLOAT, // Small Depth
		DXGI_FORMAT_R32G32B32A32_FLOAT, // VolumetricLight
		DXGI_FORMAT_R32G32B32A32_FLOAT, // VolymetricLightBlurred
		DXGI_FORMAT_R16_FLOAT, // VolymetricLightDepth
		DXGI_FORMAT_R32G32B32A32_FLOAT, // Summarize
		DXGI_FORMAT_R32G32B32A32_FLOAT, // Summarize FXAA
		DXGI_FORMAT_R32G32B32A32_FLOAT, // Summarize Gamme Correction
	};

	DirectX::XMINT2 sizes[DeferredResource::NrOfDeferredViews] = {
		DirectX::XMINT2(scd.Width, scd.Height), // Albedo
		DirectX::XMINT2(scd.Width, scd.Height), // Normal
		DirectX::XMINT2(scd.Width, scd.Height), // Roughness
		DirectX::XMINT2(scd.Width, scd.Height), // Metallicness
		DirectX::XMINT2(scd.Width, scd.Height), // Emission
		DirectX::XMINT2(scd.Width, scd.Height), // ViewPosition
		DirectX::XMINT2(scd.Width, scd.Height), // Refraction
		DirectX::XMINT2(scd.Width / 2, scd.Height / 2), // Reflections
		DirectX::XMINT2(scd.Width, scd.Height), // WorldPosition
		DirectX::XMINT2(scd.Width, scd.Height), // WorldNormal
		DirectX::XMINT2(scd.Width, scd.Height), // AmbientOcclusionBlurred
		DirectX::XMINT2(scd.Width, scd.Height), // AmbientOcclusion
		DirectX::XMINT2(scd.Width / 4, scd.Height / 4), // Glow Horizontal
		DirectX::XMINT2(scd.Width / 4, scd.Height / 4), // Glow Vertical
		DirectX::XMINT2(scd.Width / SMALLDEPTHSIZE, scd.Height / SMALLDEPTHSIZE), // Small Depth
		DirectX::XMINT2(scd.Width / 4, scd.Height / 4), // VolumetricLight
		DirectX::XMINT2(scd.Width, scd.Height), // VolymetricLightBlurred
		DirectX::XMINT2(scd.Width / 4, scd.Height / 4), // VolymetricLightDepth
		DirectX::XMINT2(scd.Width, scd.Height), // Summarize
		DirectX::XMINT2(scd.Width, scd.Height), // Summarize FXAA
		DirectX::XMINT2(scd.Width, scd.Height), // Summarize Gamma Correction
	};

	for (size_t i = 0; i < DeferredResource::NrOfDeferredViews; i++)
	{
		Microsoft::WRL::ComPtr<ID3D11Texture2D> tex2d;
		CreateTexture2D(tex2d, sizes[i],
			formats[i],
			D3D11_USAGE_DEFAULT,
			D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE);
		CreateShaderResourceView(m_deferredSRVs[i], tex2d);
		CreateRenderTargetView(m_deferredRTVs[i], tex2d);
	}
}

void Graphics::create2DRenderTarget(IDXGISwapChain1* swapChain)
{
	if (m_2DdeviceContext)
	{
		m_2DdeviceContext.Reset();
	}
	Microsoft::WRL::ComPtr<IDXGISurface> m_2Dsurface;
	Microsoft::WRL::ComPtr<ID2D1Bitmap1> m_2Dbitmap;

	// NEW VERSION https://docs.microsoft.com/en-us/archive/msdn-magazine/2013/may/windows-with-c-introducing-direct2d-1-1
	HRESULT hr2 = m_2Ddevice->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, m_2DdeviceContext.GetAddressOf());
	if (FAILED(hr2))
	{
		ErrorLogger::logError("(Graphics::create2DRenderTarget) Failed creating the 2DDeviceContext!", hr2);
	}

	HRESULT hr3 = m_swapChain->GetBuffer(0, __uuidof(m_2Dsurface), reinterpret_cast<void**>(m_2Dsurface.ReleaseAndGetAddressOf()));
	if (FAILED(hr3))
	{
		ErrorLogger::logError("(Graphics::create2DRenderTarget) Failed getting the surface of the swapchain!", hr3);
	}

	auto props = D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE));
	/*Microsoft::WRL::ComPtr<ID2D1Bitmap1> bitmap;*/
	HRESULT hr4 = m_2DdeviceContext->CreateBitmapFromDxgiSurface(m_2Dsurface.Get(), props, m_2Dbitmap.GetAddressOf());
	if (FAILED(hr4))
	{
		ErrorLogger::logError("(Graphics::create2DRenderTarget)", hr4);
	}
	m_2DdeviceContext->SetTarget(m_2Dbitmap.Get());
}

DirectX::XMINT2 Graphics::getScreenSize() const
{
	if (m_swapChain.Get() == nullptr)
	{
		ErrorLogger::logError("(Graphics::getScreenSize) Tried fetching screen size with uninitialized swapchain!");
		return DirectX::XMINT2();
	}

	DXGI_SWAP_CHAIN_DESC1 scd;
	HRESULT hr = m_swapChain->GetDesc1(&scd);
	if (FAILED(hr))
	{
		ErrorLogger::logError("(Graphics::getScreenSize) Failed fetching screen size in swapchain!");
		return DirectX::XMINT2();
	}
	return DirectX::XMINT2(scd.Width, scd.Height);
}

DirectX::XMINT2 Graphics::getWindowSize() const {
	RECT rect;
	if (!GetWindowRect(m_handlePtr, &rect))
	{
		ErrorLogger::logError("(Graphics::getWindowSize) Failed fetching window size!");
		return DirectX::XMINT2();
	}
	return DirectX::XMINT2(rect.right - rect.left, rect.bottom - rect.top);
}

void Graphics::drawPipelineInstances(std::vector<std::shared_ptr<PipelineInstanceBase>>& instances)
{
	PipelineInstanceBase* previousInstance = nullptr;
	PipelineState* previousState = nullptr;

	PipelineStateIdentifier stateID = (PipelineStateIdentifier)-1;
	for (size_t i = 0; i < instances.size(); i++)
	{
		if (stateID != instances[i]->m_stateIdentifier)
		{
			stateID = instances[i]->m_stateIdentifier;
			m_pipelineStates[(int)stateID].bind(previousState);
			previousState = &m_pipelineStates[(int)stateID];
		}

		instances[i]->bind(previousInstance);
		instances[i]->call();
		previousInstance = instances[i].get();
	}
}

void Graphics::filterRenderable(std::vector<std::shared_ptr<PipelineInstanceBase>>& instances)
{
	for (size_t i = 0; i < instances.size(); i++)
	{
		if (!instances[i]->m_draw)
		{
			instances[i]->m_bound = false;
			instances.erase(instances.begin() + i);
			i--;
		}
		else
			instances[i]->m_draw = false;
	}
}
void Graphics::filterRenderable(std::vector<std::shared_ptr<DrawablePointLight>>& instances)
{
	for (size_t i = 0; i < instances.size(); i++)
	{
		if (!instances[i]->m_draw)
		{
			instances[i]->m_bound = false;
			instances.erase(instances.begin() + i);
			i--;
		}
		else
			instances[i]->m_draw = false;
	}
}
void Graphics::filterRenderable(std::vector<std::shared_ptr<DrawableSpotlight>>& instances)
{
	for (size_t i = 0; i < instances.size(); i++)
	{
		if (!instances[i]->m_draw)
		{
			instances[i]->m_bound = false;
			instances.erase(instances.begin() + i);
			i--;
		}
		else
			instances[i]->m_draw = false;
	}
}
void Graphics::filterRenderable(std::vector<std::shared_ptr<OutlineRequest>>& instances)
{
	for (size_t i = 0; i < instances.size(); i++)
	{
		if (!instances[i]->m_draw)
		{
			instances[i]->m_bound = false;
			instances.erase(instances.begin() + i);
			i--;
		}
		else
			instances[i]->m_draw = false;
	}
}
void Graphics::filterRenderable(std::vector<std::shared_ptr<DrawableOctree<DrawableObject*>>>& instances)
{
	for (size_t i = 0; i < instances.size(); i++)
	{
		if (!instances[i]->m_draw)
		{
			instances[i]->m_bound = false;
			instances.erase(instances.begin() + i);
			i--;
		}
		else
			instances[i]->m_draw = false;
	}
}

DirectX::XMINT2 Graphics::getClientSize() const
{
	RECT rect;
	if (!GetClientRect(m_handlePtr, &rect))
	{
		ErrorLogger::logError("(Graphics::getClientSize) Failed fetching window size!");
		return DirectX::XMINT2();
	}
	return DirectX::XMINT2(rect.right - rect.left, rect.bottom - rect.top);
}

bool Graphics::SetWindowStyle_Windowed(HWND handle)
{
	DWORD windowStyle = WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_VISIBLE;
	LONG_PTR ret =
		SetWindowLongPtr(handle, GWL_STYLE, windowStyle);
	if (!SetWindowPos(
		handle, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED)) {
		// error
		DWORD er = GetLastError();
		ErrorLogger::logError("(Graphics::SetWindowStyle_Windowed) Failed changing window settings. Error Code: " + std::to_string(er));
	}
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

void Graphics::imgui_properties_settings()
{
	if (ImGui::BeginTabBar("##rendering"))
	{
		if (ImGui::BeginTabItem("Rendering Info"))
		{
			size_t modelSum = 0;
			for (size_t i = 0; i < m_debugDrawModelBatches.size(); i++)
				modelSum += m_debugDrawModelBatches[i]->getCapacity();
			if (ImGui::TreeNode("DebugDrawModel", "DebugDraw(Models): %i", (int)modelSum))
			{
				for (size_t i = 0; i < m_debugDrawModelBatches.size(); i++)
					ImGui::Text("Model(%s): %i", m_debugDrawModelBatches[i]->getMeshName().c_str(), m_debugDrawModelBatches[i]->getCapacity());
				ImGui::TreePop();
			}
			ImGui::Text("ObjectOutlines: %i", m_outlineRequests.size());
			ImGui::Text("DebugDraw(Lines): %i", m_debugDrawLineBatch.getCapacity());
			ImGui::Text("DebugDraw(SRVs): %i", m_debugDrawSRVs.getCapacity());
			if (ImGui::TreeNode("##lights", ("Lights: " + std::to_string(m_pointLights.size() + m_spotlights.size())).c_str()))
			{
				ImGui::Text(("Point Lights: " + std::to_string(m_pointLights.size())).c_str());
				ImGui::Text(("Directional Lights: " + std::to_string(m_spotlights.size())).c_str());
				ImGui::TreePop();
			}
			for (size_t i = 0; i < RenderingSection::NrOfRenderingSections; i++)
			{
				std::string instStr = "";
				instStr += "Instances(" + RenderingSectionToString((RenderingSection)i) + "): ";
				instStr += std::to_string(m_pipelineInstances[i].size());
				ImGui::Text(instStr.c_str());
			}
			std::string preview = (m_renderingOverview == -1 ? "Deferred" : toString(m_renderingOverview));
			ImGui::SetNextItemWidth(120);
			if (ImGui::BeginCombo("Deferred View", preview.c_str()))
			{
				for (size_t i = 0; i < DeferredResource::NrOfDeferredViews + 1; i++)
				{
					std::string title = (i == DeferredResource::NrOfDeferredViews ? "Deferred" : toString((DeferredResource)i));
					bool selected = (i == DeferredResource::NrOfDeferredViews ? m_renderingOverview == -1 : m_renderingOverview == i);
					if (ImGui::MenuItem(title.c_str(), NULL, &selected, true))
					{
						m_renderingOverview = (i == DeferredResource::NrOfDeferredViews ? (DeferredResource)-1 : (DeferredResource)i);
					}
				}
				ImGui::EndCombo();
			}
			float4 ambient = m_cbuffer_ambient;
			if (ImGui::InputFloat4("Ambient (Color, Weight)", (float*)&ambient))
			{
				m_cbuffer_ambient.set(ambient);
				m_cbuffer_ambient.updateBuffer();
			}
			if (ImGui::InputFloat("Gamma (Correction)", &m_gamma))
			{
				m_cbuffer_gamma.set(float4(m_gamma, 0, 0, 0));
				m_cbuffer_gamma.updateBuffer();
			}
			ImGui::EndTabItem();
		}

		if (ImGui::BeginTabItem("Post Processing"))
		{
			ImGui::Checkbox("VSync", &m_vsync);
			ImGui::Checkbox("FXAA", &m_enableFXAA);
			ImGui::Checkbox("Gamma Correction", &m_enableGammaCorrection);
			ImGui::Checkbox("Bloom", &m_bloomEnabled);
			ImGui::SameLine();
			if (ImGui::TreeNode("##bloom"))
			{
				ImGui::PushItemWidth(150);
				ImGui::SliderFloat("Bloom extract: ", &m_bloomExtractParameter, 0.1f, 0.9f, "%.001f");
				ImGui::SliderFloat("Bloom blur size: ", &m_bloomBlurSize, 1, 10, "%1.0f");
				ImGui::SliderFloat("Bloom effect: ", &m_bloomEffect, 0, 10, "%.01f");
				ImGui::SliderFloat("Bloom saturation: ", &m_bloomSaturation, 0, 10, "%.01f");
				ImGui::PopItemWidth();
				ImGui::TreePop();
			}
			ImGui::Checkbox("Glow", &m_enableGlow);
			ImGui::SameLine();
			if (ImGui::TreeNode("##glow")) {
				ImGui::PushItemWidth(150);
				if (ImGui::SliderInt("Glow Samples: ", &m_cbuffer_glowIntensity.size, 1, 100))
					m_cbuffer_glowIntensity.updateBuffer();
				if (ImGui::SliderFloat("Glow Deviation: ", &m_cbuffer_glowIntensity.gaussianDeviation, 0, 1))
					m_cbuffer_glowIntensity.updateBuffer();
				ImGui::PopItemWidth();
				ImGui::TreePop();
			}
			if (ImGui::TreeNode("TerrainMineralProperties")) {
				ImGui::PushItemWidth(150);
				bool update = false;
				update |= ImGui::ColorPicker3("Color", (float*)&m_cbuffer_terrainMineralProperties.color);
				update |= ImGui::SliderFloat("Depth Radiance: ", &m_cbuffer_terrainMineralProperties.depthRadiance, 0.f, 500.f);
				update |= ImGui::SliderInt("Sample Steps: ", &m_cbuffer_terrainMineralProperties.sampleSteps, 1, 10);
				if (ImGui::TreeNode("Voronoi")) {
					update |= ImGui::SliderFloat("Grid Resolution: ", &m_cbuffer_terrainMineralProperties.voronoi_gridResolution, 1.f, 10.f);
					update |= ImGui::SliderInt("Level: ", &m_cbuffer_terrainMineralProperties.voronoi_level, 1, 10);
					update |= ImGui::SliderFloat("Scale: ", &m_cbuffer_terrainMineralProperties.voronoi_scale, 0.5f, 2.f);
					update |= ImGui::SliderFloat("Degree: ", &m_cbuffer_terrainMineralProperties.voronoi_degree, 0.f, 360.f);
					update |= ImGui::SliderFloat("Power: ", &m_cbuffer_terrainMineralProperties.voronoi_power, 1.f, 10.f);
					ImGui::TreePop();
				}
				if (update)
					m_cbuffer_terrainMineralProperties.updateBuffer();
				ImGui::PopItemWidth();
				ImGui::TreePop();
			}
			ImGui::Checkbox("Volymetric Light", &m_drawVolymetricLight);
			ImGui::SameLine();
			if (ImGui::TreeNode("##volymetriclight")) {
				ImGui::PushItemWidth(150);
				bool update = false;
				update |= ImGui::SliderInt("Pointlight Samples: ", &m_cbuffer_volymetricLightSettings.pointlight_samples, 3, 30);
				update |= ImGui::SliderInt("Spotlight Samples: ", &m_cbuffer_volymetricLightSettings.spotlight_samples, 3, 30);
				update |= ImGui::SliderFloat("PointLight Fog Intensity: ", &m_cbuffer_volymetricLightSettings.pointlight_fogIntensity, 0, 10);
				update |= ImGui::SliderFloat("Spotlight Fog Intensity: ", &m_cbuffer_volymetricLightSettings.spotlight_fogIntensity, 0, 10);
				update |= ImGui::SliderFloat("Absorbption Coefficient (toEye): ", &m_cbuffer_volymetricLightSettings.absorbptionCoefficient_toEye, 0, 15);
				update |= ImGui::SliderFloat("Absorbption Coefficient (Pointlight): ", &m_cbuffer_volymetricLightSettings.absorbptionCoefficient_pointlight, 0, 15);
				update |= ImGui::SliderFloat("Absorbption Coefficient (Spotlight): ", &m_cbuffer_volymetricLightSettings.absorbptionCoefficient_spotlight, 0, 15);
				update |= ImGui::SliderFloat("Scattering Delta Distance: ", &m_cbuffer_volymetricLightSettings.scatteringDeltaDistance, 0, 1);
				update |= ImGui::ColorPicker3("Fog Color", (float*)&m_cbuffer_volymetricLightSettings.fogColor);
				if (update)
					m_cbuffer_volymetricLightSettings.updateBuffer();
				ImGui::PopItemWidth();
				ImGui::TreePop();
			}
			ImGui::Checkbox("Shadow Mapping", &m_useShadowMapping);
			m_ssao.imgui_properties();
			ImGui::SameLine();
			if (ImGui::TreeNode("##fog"))
			{
				ImGui::PushItemWidth(150);
				bool change = false;
				change |= ImGui::SliderFloat("density", &m_fogCbuffer.density, 0, 0.2f);
				change |= ImGui::SliderFloat("min dist", &m_fogCbuffer.minDistance, 0, 1.f);
				change |= ImGui::SliderFloat("max occlusion", &m_fogCbuffer.maxThickness, 0, 1.f);

				float col[3] = { m_fogCbuffer.color.x, m_fogCbuffer.color.y, m_fogCbuffer.color.z };
				if (ImGui::ColorEdit3("color", col))
				{
					m_fogCbuffer.color = float3(col[0], col[1], col[2]);
					change = true;
				}
				ImGui::PopItemWidth();
				ImGui::TreePop();
				if (change)
					m_fogCbuffer.updateBuffer();

			}

			ImGui::Checkbox("Point Light Heatmap (Debug)", &m_drawLightHeatmap);
			ImGui::Checkbox("Spotlight Heatmap (Debug)", &m_drawSpotlightHeatmap);
			ImGui::EndTabItem();
		}

		if (ImGui::BeginTabItem("Cameras"))
		{
			for (size_t i = 0; i < CAMERA_COUNT; i++)
			{
				std::string id = "Camera " + std::to_string(i);
				if (m_activeCamera == i)
					id += " [Active]";
				if (ImGui::TreeNode(id.c_str()))
				{
					m_cameras[i].imgui_properties();
					ImGui::TreePop();
				}
			}
			ImGui::EndTabItem();
		}

		ImGui::EndTabBar();
	}
}

void Graphics::resize(UINT width, UINT height)
{
	//ErrorLogger::log("(Graphics::resize) change size: " + std::to_string(width) + " " + std::to_string(height));

	if (m_device.Get() == nullptr)
		return; // is not initilized

	// 1. clear the existing references to the backbuffer
	ID3D11ShaderResourceView* srvNULL[D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT] = { nullptr };
	Graphics3D::PSSetShaderResources(0, ARRAYSIZE(srvNULL), srvNULL);
	ID3D11RenderTargetView* nullView[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT] = { nullptr };
	Graphics3D::OMSetRenderTargets(ARRAYSIZE(nullView), nullView, nullptr);
	m_backbufferRTV.Reset();
	m_depthBufferDSV.Reset();
	//m_2DdeviceContext.Reset();
	//m_2Dsurface.Reset();
	//m_2Dbitmap.Reset();
	m_2DdeviceContext->SetTarget(nullptr);
	Graphics3D::Flush(); // Sends queued-up commands in the command buffer to the GPU
	clearPipelineStates();

	// 2. Resize the existing swapchain
	DXGI_SWAP_CHAIN_DESC1 sc_desc;
	HRESULT hr_gd = m_swapChain->GetDesc1(&sc_desc);
	if (FAILED(hr_gd))
		ErrorLogger::logError("(Graphics::resize) Failed getting swapChain description", hr_gd);

	HRESULT hr = m_swapChain->ResizeBuffers(2, width, height, sc_desc.Format, DXGI_SWAP_CHAIN_FLAG::DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH);
	if (FAILED(hr))
		ErrorLogger::logError("(Graphics::resize) Failed resizing swapchain buffers", hr);

	// 5. Make sure other parts in program update with new screen sizes.
	createBackBuffer(m_swapChain.Get());
	createDepthBuffer(m_swapChain.Get());
	createDeferredViews(m_swapChain.Get());
	create2DRenderTarget(m_swapChain.Get());
	createBloomResources(m_swapChain.Get());

	// mark pipeline states to be updated
	m_updatePipelineStates = true;

	// Screen Size Constant Buffer
	m_cbuffer_screenSize.x = (float)width;
	m_cbuffer_screenSize.y = (float)height;
	m_cbuffer_screenSize.updateBuffer();

	// Viewport
	m_viewport.Width = (FLOAT)width;
	m_viewport.Height = (FLOAT)height;
	m_viewport.MinDepth = 0.0f;
	m_viewport.MaxDepth = 1.0f;
	m_viewport.TopLeftX = 0;
	m_viewport.TopLeftY = 0;

	// Cameras
	for (size_t i = 0; i < CAMERA_COUNT; i++)
		m_cameras[i].projectionProperties().m_aspectRatio = (float)width / height; // set new aspect ratio

	// Send out the new screen resolution
	DelegateResolutionEvent event;
	event.clientWidth = getScreenSize().x;
	event.clientHeight = getScreenSize().y;
	event.dispatch();
}

void Graphics::requestResize(UINT width, UINT height)
{
	DXGI_SWAP_CHAIN_DESC1 sc_desc;
	HRESULT hr_gd = m_swapChain->GetDesc1(&sc_desc);
	if (FAILED(hr_gd))
		ErrorLogger::logError("(Graphics::requestResize) Failed getting swapChain description", hr_gd);

	DXGI_MODE_DESC modeDesc = { 0 };
	modeDesc.Width = width;
	modeDesc.Height = height;
	modeDesc.Format = sc_desc.Format;
	modeDesc.Scaling = DXGI_MODE_SCALING::DXGI_MODE_SCALING_UNSPECIFIED;
	HRESULT hr_rt = m_swapChain->ResizeTarget(&modeDesc); // will generate WM_SIZE window event if needed
	if (FAILED(hr_rt))
		ErrorLogger::logError("(Graphics::requestResize) Failed resizing swapChain target", hr_rt);
}

void Graphics::setScreenMode(HWND handle, ScreenMode mode, UINT width, UINT height)
{
	//if (m_screenMode == mode)
	//	return; // no changes

	//ErrorLogger::log("WinMode(" + std::to_string((int)mode) + "): " + std::to_string(width) + " " + std::to_string(height));

	setFullscreen(false);

	RECT desktop;
	HWND hDesktop;
	WinResizeEvent resizeEvent;
	switch (mode)
	{
	case ScreenMode::Screen_Windowed:
		SetWindowStyle_Windowed(handle);
		resizeEvent.width = width;
		resizeEvent.height = height;
		resizeEvent.dispatch();
		break;
	case ScreenMode::Screen_Fullscreen:
		SetWindowStyle_Windowed(handle);
		resizeEvent.width = width;
		resizeEvent.height = height;
		resizeEvent.dispatch(); // change resolution before fullscreen to reduce flickering
		setFullscreen(true); // enabling fullscreen will generate WM_SIZE event with strange client size
		resizeEvent.dispatch(); // overwrite window size again to ensure correct client size
		break;
	case ScreenMode::Screen_Borderless:
		hDesktop = GetDesktopWindow();
		GetWindowRect(hDesktop, &desktop);
		SetWindowStyle_Borderless(handle);
		resizeEvent.width = desktop.right;
		resizeEvent.height = desktop.bottom;
		resizeEvent.dispatch();
		break;
	}
	m_screenMode = mode;
}

void Graphics::initilize(HWND handle)
{
	m_handlePtr = handle;

	createDirect3DContext(handle);
	initImGui(handle);

	m_commonStates = std::make_unique<DirectX::CommonStates>(getDevice());
	m_bpostProcess = std::make_unique<DirectX::BasicPostProcess>(getDevice());
	m_dualpostProcess = std::make_unique<DirectX::DualPostProcess>(getDevice());

	createResources();

	m_fogCbuffer.init();
}

void Graphics::initialiseBasic(HWND handle)
{
	m_handlePtr = handle;

	// Set flags for the device context
	UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
#if defined(DEBUG) || defined(_DEBUG)
	flags |= D3D11_CREATE_DEVICE_DEBUG;
#endif

	// Create devices
	HRESULT hr = D3D11CreateDevice(nullptr,
		D3D_DRIVER_TYPE_HARDWARE,
		nullptr,
		flags,
		nullptr, 0,
		D3D11_SDK_VERSION,
		m_device.GetAddressOf(),
		nullptr,
		m_deviceContext.GetAddressOf());
	if (FAILED(hr))
		ErrorLogger::logError("(D3DGame::initialiseBasic) Failed creating the direct3D devices!", hr);

	// using the directx11 device to create a dxdevice needed for 2D rendering
	HRESULT hr1 = m_device.As(&m_dxdevice);
	if (FAILED(hr1))
		ErrorLogger::logError("(D3DGame::initialiseBasic) Failed creating the dxdevice!", hr1);

	HRESULT hr2 = m_dxdevice->GetAdapter(m_adapter.GetAddressOf());
	if (FAILED(hr2))
		ErrorLogger::logError("(D3DGame::initialiseBasic) Failed fetching the adapter from the dxdevice!", hr2);

	HRESULT hr3 = m_adapter->GetParent(__uuidof(m_factory), reinterpret_cast<void**>(m_factory.GetAddressOf()));
	if (FAILED(hr3))
		ErrorLogger::logError("(D3DGame::initialiseBasic) Failed using adapter to create a dxfactory!", hr3);

	// clear out the struct for use
	DXGI_SWAP_CHAIN_DESC1 scd = {};

	// fill the swap chain description struct
	scd.BufferCount = 2;									// one back buffer
	scd.Format = DXGI_FORMAT_B8G8R8A8_UNORM;				// use 32-bit color
	scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;		// how swap chain is to be used
	scd.SampleDesc.Count = 1;								// how many multisamples
	scd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;

	HRESULT hr4 = m_factory->CreateSwapChainForHwnd(
		m_device.Get(),
		handle,
		&scd,
		nullptr,
		nullptr,
		m_swapChain.GetAddressOf());
	if (FAILED(hr4))
		ErrorLogger::logError("(D3DGame::initialiseBasic) Failed creating the swap chain!", hr4);

	// create resources
	createBackBuffer(m_swapChain.Get());
	createDepthBuffer(m_swapChain.Get());

	// set viewport
	m_swapChain->GetDesc1(&scd);
	m_viewport.Width = (FLOAT)scd.Width;
	m_viewport.Height = (FLOAT)scd.Height;
	m_viewport.MinDepth = 0.0f;
	m_viewport.MaxDepth = 1.0f;
	m_viewport.TopLeftX = 0;
	m_viewport.TopLeftY = 0;

	initImGui(handle);
}

void Graphics::clearRenderingResources(float4 color)
{
	// clear render target
	float clearColor[] = { color.x,color.y,color.z,color.w };
	Graphics3D::ClearRenderTargetView(m_backbufferRTV.Get(), clearColor);
	// clear depth
	Graphics3D::ClearDepthStencilView(m_depthBufferDSV.Get(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1, 0);
	Graphics3D::ClearDepthStencilView(m_DSV_viewspace.Get(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1, 0);
	// clear deferred views
	float clearDeferred[] = { 0, 0, 0, 0 };
	for (size_t i = 0; i < DeferredResource::NrOfDeferredViews; i++)
	{
		if ((DeferredResource)i == DeferredResource::Deferred_Summarise)
		{
			Graphics3D::ClearRenderTargetView(m_deferredRTVs[i].Get(), clearColor);
		}
		else if (m_deferredRTVs[i].Get() != nullptr)
		{
			Graphics3D::ClearRenderTargetView(m_deferredRTVs[i].Get(), clearDeferred);
		}
	}
	for (size_t i = 0; i < 2; i++)
	{
		Graphics3D::ClearRenderTargetView(m_bloomRTV[i].Get(), clearDeferred);
	}
}

void Graphics::drawSpotlights_batch()
{
	// Bind BackBuffer, DepthBuffer and viewport
	Graphics3D::OMSetRenderTargets(1, m_deferredRTVs[DeferredResource::Deferred_Summarise].GetAddressOf(), m_depthBufferDSV.Get());
	Graphics3D::RSSetViewports(1, &m_viewport);

	// Bind States
	float blendFactor[4] = { 0 };
	Graphics3D::OMSetBlendState(m_commonStates->Additive(), blendFactor, 0xffffffff);
	Graphics3D::OMSetDepthStencilState(m_DSS_DepthNoneAndStencilRead.Get(), 1);
	Graphics3D::RSSetState(m_commonStates->CullCounterClockwise());

	// Bind Deferred Views
	ID3D11ShaderResourceView* srvs[DeferredResource::NrOfDeferredViews] = { nullptr };
	for (size_t i = 0; i < DeferredResource::NrOfDeferredViews; i++)
		srvs[i] = m_deferredSRVs[i].Get();
	Graphics3D::PSSetShaderResources(0, DeferredResource::NrOfDeferredViews, srvs);

	// Bind Vertex Data
	m_vbuffer_quad.bind(0);
	Graphics3D::IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// Bind Constant Buffers
	m_cbuffer_screenCoords.bindVS(0);
	m_cbuffer_screenSize.bindPS(0);
	m_cbuffer_spotlightBatch.bindPS(2); // light
	m_cbuffer_volymetricLightSettings.bindPS(3);

	// Set Sampler
	ID3D11SamplerState* samplers[] = { m_commonStates->PointClamp() };
	Graphics3D::PSSetSamplers(0, 1, samplers);

	// Bind Shader
	m_shader_deferredSpotlight.bindShadersAndLayout();

	// Draw spotlights
	float4x4 viewMat = getActiveCamera().getViewMatrix();
	float4x4 invTraViewMat = viewMat.Invert().Transpose();
	for (size_t x = 0; x < m_lightRectPasses.size(); x++)
	{
		for (size_t y = 0; y < m_lightRectPasses[x].size(); y++)
		{
			float4 uvRect = m_lightRectPasses[x][y];
			m_cbuffer_screenCoords.set(uvRect);
			m_cbuffer_screenCoords.updateBuffer();

			m_cbuffer_spotlightBatch.m_lightCount = 0;
			for (size_t iLight = 0; iLight < m_spotlights.size(); iLight++)
			{
				float4 lightUVRect = m_spotlights_screenRect[iLight];
				bool insideChunk = (lightUVRect.x < uvRect.z&& lightUVRect.y < uvRect.w&& lightUVRect.z > uvRect.x&& lightUVRect.w > uvRect.y);
				bool correctTexture = (m_spotlights[iLight]->m_srv_lightCookie.Get() == nullptr);
				bool useShadowMap = m_useShadowMapping && m_spotlights[iLight]->m_useShadowMapping;
				if (insideChunk && correctTexture && !useShadowMap)
				{
					// Transform to view space
					SpotlightBufferData data = m_spotlights[iLight]->m_data;
					data.m_position = float3::Transform(data.m_position, viewMat);
					data.m_direction = float3::TransformNormal(data.m_direction, invTraViewMat);

					// Set buffers
					m_cbuffer_spotlightBatch.m_lights[m_cbuffer_spotlightBatch.m_lightCount] = data;
					m_cbuffer_spotlightBatch.m_lightCount++;
				}
				// draw if batch is full or if last light
				bool isBufferFull = m_cbuffer_spotlightBatch.m_lightCount == LIGHTBATCH_COUNT;
				bool isLastLightAndBufferNotEmpty = (m_cbuffer_spotlightBatch.m_lightCount > 0 && iLight == m_spotlights.size() - 1);
				if (isBufferFull || isLastLightAndBufferNotEmpty)
				{
					// update lightbatch buffer
					m_cbuffer_spotlightBatch.updateBuffer();
					// Draw
					Graphics3D::Draw(6, 0);

					// reset light batch
					m_cbuffer_spotlightBatch.m_lightCount = 0;
				}
			}
		}
	}

}

void Graphics::drawSpotlights_batch_cookie()
{
	// Bind BackBuffer, DepthBuffer and viewport
	Graphics3D::OMSetRenderTargets(1, m_deferredRTVs[DeferredResource::Deferred_Summarise].GetAddressOf(), m_depthBufferDSV.Get());
	Graphics3D::RSSetViewports(1, &m_viewport);

	// Bind States
	float blendFactor[4] = { 0 };
	Graphics3D::OMSetBlendState(m_commonStates->Additive(), blendFactor, 0xffffffff);
	Graphics3D::OMSetDepthStencilState(m_DSS_DepthNoneAndStencilRead.Get(), 1);
	Graphics3D::RSSetState(m_commonStates->CullCounterClockwise());

	// Bind Deferred Views
	ID3D11ShaderResourceView* srvs[DeferredResource::NrOfDeferredViews] = { nullptr };
	for (size_t i = 0; i < DeferredResource::NrOfDeferredViews; i++)
		srvs[i] = m_deferredSRVs[i].Get();
	Graphics3D::PSSetShaderResources(0, DeferredResource::NrOfDeferredViews, srvs);

	// Bind Vertex Data
	m_vbuffer_quad.bind(0);
	Graphics3D::IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// Bind Constant Buffers
	m_cbuffer_screenCoords.bindVS(0);
	m_cbuffer_screenSize.bindPS(0);
	m_cbuffer_spotlightBatch.bindPS(2); // light
	m_cbuffer_volymetricLightSettings.bindPS(3);

	// Bins Shader
	m_shader_deferredCookieSpotlight.bindShadersAndLayout();

	// Set Sampler
	ID3D11SamplerState* samplers[] = { m_commonStates->PointClamp() };
	Graphics3D::PSSetSamplers(0, 1, samplers);

	// Draw spotlights with cookies
	float4x4 viewMat = getActiveCamera().getViewMatrix();
	float4x4 invTraViewMat = viewMat.Invert().Transpose();
	for (size_t x = 0; x < m_lightRectPasses.size(); x++)
	{
		for (size_t y = 0; y < m_lightRectPasses[x].size(); y++)
		{
			float4 uvRect = m_lightRectPasses[x][y];
			m_cbuffer_screenCoords.set(uvRect);
			m_cbuffer_screenCoords.updateBuffer();

			for (size_t iTexture = 0; iTexture < m_spotlight_cookieCollection.size(); iTexture++)
			{
				// bind texture
				Graphics3D::PSSetShaderResources(10, 1, m_spotlight_cookieCollection[iTexture].GetAddressOf());
				// draw batch
				m_cbuffer_spotlightBatch.m_lightCount = 0;
				for (size_t iLight = 0; iLight < m_spotlights.size(); iLight++)
				{
					float4 lightUVRect = m_spotlights_screenRect[iLight];
					bool insideChunk = (lightUVRect.x < uvRect.z&& lightUVRect.y < uvRect.w&& lightUVRect.z > uvRect.x&& lightUVRect.w > uvRect.y);
					bool correctTexture = (m_spotlights[iLight]->m_srv_lightCookie.Get() == m_spotlight_cookieCollection[iTexture].Get());
					bool useShadowMap = m_useShadowMapping && m_spotlights[iLight]->m_useShadowMapping;
					if (insideChunk && correctTexture && !useShadowMap)
					{
						// Transform to view space
						SpotlightBufferData data = m_spotlights[iLight]->m_data;
						data.m_position = float3::Transform(data.m_position, viewMat);
						data.m_direction = float3::TransformNormal(data.m_direction, invTraViewMat);
						data.m_direction.Normalize();
						float3 lightUp = float3::TransformNormal(float3(0, 1, 0), invTraViewMat);
						lightUp.Normalize();
						data.viewMat = float4x4(DirectX::XMMatrixLookToLH(
							data.m_position,
							data.m_direction,
							lightUp)).Transpose();

						// Set buffers
						m_cbuffer_spotlightBatch.m_lights[m_cbuffer_spotlightBatch.m_lightCount] = data;
						m_cbuffer_spotlightBatch.m_lightCount++;
					}
					// draw if batch is full or if last light
					bool isBufferFull = m_cbuffer_spotlightBatch.m_lightCount == LIGHTBATCH_COUNT;
					bool isLastLightAndBufferNotEmpty = (m_cbuffer_spotlightBatch.m_lightCount > 0 && iLight == m_spotlights.size() - 1);
					if (isBufferFull || isLastLightAndBufferNotEmpty)
					{
						// update lightbatch buffer
						m_cbuffer_spotlightBatch.updateBuffer();
						// Draw
						Graphics3D::Draw(6, 0);

						// reset light batch
						m_cbuffer_spotlightBatch.m_lightCount = 0;
					}
				}
			}

		}
	}

}

void Graphics::drawSpotlights_batch_volymetric()
{
	// Bind BackBuffer, DepthBuffer and viewport
	Graphics3D::OMSetRenderTargets(1, m_deferredRTVs[DeferredResource::Deferred_VolumetricLight].GetAddressOf(), nullptr);
	D3D11_TEXTURE2D_DESC tex2D_desc = Graphics3D::getTexture2DDescription(m_deferredRTVs[DeferredResource::Deferred_VolumetricLight]);
	D3D11_VIEWPORT viewport;
	viewport.Width = (FLOAT)tex2D_desc.Width;
	viewport.Height = (FLOAT)tex2D_desc.Height;
	viewport.MinDepth = 0.0f;
	viewport.MaxDepth = 1.0f;
	viewport.TopLeftX = 0;
	viewport.TopLeftY = 0;
	Graphics3D::RSSetViewports(1, &viewport);

	// Bind States
	float blendFactor[4] = { 0 };
	Graphics3D::OMSetBlendState(m_commonStates->Additive(), blendFactor, 0xffffffff);
	Graphics3D::OMSetDepthStencilState(m_commonStates->DepthNone(), 1);
	Graphics3D::RSSetState(m_commonStates->CullCounterClockwise());

	// Bind Deferred Views
	Graphics3D::PSSetShaderResources(0, 1, m_deferredSRVs[DeferredResource::Deferred_ViewPosition].GetAddressOf());

	// Bind Vertex Data
	m_vbuffer_quad.bind(0);
	Graphics3D::IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// Bind Constant Buffers
	m_cbuffer_screenCoords.bindVS(0);
	m_cbuffer_targetSize.set(float4((float)tex2D_desc.Width, (float)tex2D_desc.Height, 0, 0));
	m_cbuffer_targetSize.updateBuffer();
	m_cbuffer_targetSize.bindPS(0);
	m_cbuffer_spotlightBatch.bindPS(2);
	m_cbuffer_volymetricLightSettings.bindPS(3);
	Graphics3D::PSSetConstantBuffers(4, 1, getActiveCamera().getConstantBuffer_CameraProjectionProperties().GetAddressOf());

	// Bind Shader
	m_shader_deferredSpotlight_volymetricLight.bindShadersAndLayout();

	// Set Sampler
	ID3D11SamplerState* samplers[] = { m_commonStates->PointClamp() };
	Graphics3D::PSSetSamplers(0, 1, samplers);

	// Draw spotlight volymetric light
	float4x4 viewMat = getActiveCamera().getViewMatrix();
	float4x4 invTraViewMat = viewMat.Invert().Transpose();
	for (size_t x = 0; x < m_lightRectPasses.size(); x++)
	{
		for (size_t y = 0; y < m_lightRectPasses[x].size(); y++)
		{
			float4 uvRect = m_lightRectPasses[x][y];
			m_cbuffer_screenCoords.set(uvRect);
			m_cbuffer_screenCoords.updateBuffer();

			m_cbuffer_spotlightBatch.m_lightCount = 0;
			for (size_t iLight = 0; iLight < m_spotlights.size(); iLight++)
			{
				float4 lightUVRect = m_spotlights_screenRect[iLight];
				bool insideChunk = (lightUVRect.x < uvRect.z&& lightUVRect.y < uvRect.w&& lightUVRect.z > uvRect.x&& lightUVRect.w > uvRect.y);
				bool usingVolymetricLight = m_spotlights[iLight]->m_useVolymetricLight;
				bool useShadowMap = m_useShadowMapping && m_spotlights[iLight]->m_useShadowMapping;
				if (insideChunk && usingVolymetricLight && !useShadowMap)
				{
					// Transform to view space
					SpotlightBufferData data = m_spotlights[iLight]->m_data;
					data.m_position = float3::Transform(data.m_position, viewMat);
					data.m_direction = float3::TransformNormal(data.m_direction, invTraViewMat);
					data.m_direction.Normalize();
					float3 lightUp = float3::TransformNormal(float3(0, 1, 0), invTraViewMat);
					lightUp.Normalize();
					data.viewMat = float4x4(DirectX::XMMatrixLookToLH(
						data.m_position,
						data.m_direction,
						lightUp)).Transpose();

					// Set buffers
					m_cbuffer_spotlightBatch.m_lights[m_cbuffer_spotlightBatch.m_lightCount] = data;
					m_cbuffer_spotlightBatch.m_lightCount++;
				}
				// draw if batch is full or if last light
				bool isBufferFull = m_cbuffer_spotlightBatch.m_lightCount == LIGHTBATCH_COUNT;
				bool isLastLightAndBufferNotEmpty = (m_cbuffer_spotlightBatch.m_lightCount > 0 && iLight == m_spotlights.size() - 1);
				if (isBufferFull || isLastLightAndBufferNotEmpty)
				{
					// update lightbatch buffer
					m_cbuffer_spotlightBatch.updateBuffer();
					// Draw
					Graphics3D::Draw(6, 0);

					// reset light batch
					m_cbuffer_spotlightBatch.m_lightCount = 0;
				}
			}
		}
	}

}

void Graphics::drawSpotlights_shadowMap()
{
	if (m_useShadowMapping)
	{
		// Bind BackBuffer, DepthBuffer and viewport
		Graphics3D::OMSetRenderTargets(1, m_deferredRTVs[DeferredResource::Deferred_Summarise].GetAddressOf(), m_depthBufferDSV.Get());
		Graphics3D::RSSetViewports(1, &m_viewport);

		// Bind States
		float blendFactor[4] = { 0 };
		Graphics3D::OMSetBlendState(m_commonStates->Additive(), blendFactor, 0xffffffff);
		Graphics3D::OMSetDepthStencilState(m_DSS_DepthNoneAndStencilRead.Get(), 1);
		Graphics3D::RSSetState(m_commonStates->CullCounterClockwise());

		// Bind Deferred Views
		ID3D11ShaderResourceView* srvs[DeferredResource::NrOfDeferredViews] = { nullptr };
		for (size_t i = 0; i < DeferredResource::NrOfDeferredViews; i++)
			srvs[i] = m_deferredSRVs[i].Get();
		Graphics3D::PSSetShaderResources(0, DeferredResource::NrOfDeferredViews, srvs);

		// Bind Vertex Data
		m_vbuffer_quad.bind(0);
		Graphics3D::IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

		// Bind Constant Buffers
		m_cbuffer_screenCoords.bindVS(0);
		m_cbuffer_screenSize.bindPS(0);
		m_cbuffer_spotlight.bindPS(2); // light
		m_cbuffer_volymetricLightSettings.bindPS(5);

		// Bins Shader
		m_shader_deferredSpotlight_shadowMap.bindShadersAndLayout();

		// Set Sampler
		ID3D11SamplerState* samplers[] = { m_commonStates->PointClamp() };
		Graphics3D::PSSetSamplers(0, 1, samplers);

		// Draw spotlights with cookies
		float4x4 viewMat = getActiveCamera().getViewMatrix();
		float4x4 invTraViewMat = viewMat.Invert().Transpose();
		for (size_t x = 0; x < m_lightRectPasses.size(); x++)
		{
			for (size_t y = 0; y < m_lightRectPasses[x].size(); y++)
			{
				float4 uvRect = m_lightRectPasses[x][y];
				m_cbuffer_screenCoords.set(uvRect);
				m_cbuffer_screenCoords.updateBuffer();

				// Draw lights in rect
				for (size_t iLight = 0; iLight < m_spotlights.size(); iLight++)
				{
					float4 lightUVRect = m_spotlights_screenRect[iLight];
					bool insideChunk = (lightUVRect.x < uvRect.z&& lightUVRect.y < uvRect.w&& lightUVRect.z > uvRect.x&& lightUVRect.w > uvRect.y);
					bool correctTexture = (m_spotlights[iLight]->m_srv_lightCookie.Get() == nullptr);
					bool useShadowMap = m_useShadowMapping && m_spotlights[iLight]->m_useShadowMapping;
					if (insideChunk && correctTexture && useShadowMap)
					{
						// bind texture
						Graphics3D::PSSetShaderResources(11, 1, m_spotlights[iLight]->m_srv_shadowMap.GetAddressOf());

						// Transform to view space
						SpotlightBufferData data = m_spotlights[iLight]->m_data;
						data.m_position = float3::Transform(data.m_position, viewMat);
						data.m_direction = float3::TransformNormal(data.m_direction, invTraViewMat);
						data.m_direction.Normalize();
						float3 lightUp = float3::TransformNormal(float3(0, 1, 0), invTraViewMat);
						lightUp.Normalize();
						data.viewMat = float4x4(DirectX::XMMatrixLookToLH(
							data.m_position,
							data.m_direction,
							lightUp)).Transpose();

						// Set buffers
						m_cbuffer_spotlight.set(data);
						m_cbuffer_spotlight.updateBuffer();
						Graphics3D::PSSetConstantBuffers(3, 1, m_spotlights[iLight]->m_camera.getConstantBuffer_CameraMatrices().GetAddressOf());
						Graphics3D::PSSetConstantBuffers(4, 1, m_spotlights[iLight]->m_camera.getConstantBuffer_CameraProjectionProperties().GetAddressOf());

						// Draw
						Graphics3D::Draw(6, 0);
					}
				}
			}
		}
	}
}

void Graphics::drawSpotlights_shadowMap_cookie()
{
	if (m_useShadowMapping)
	{
		// Bind BackBuffer, DepthBuffer and viewport
		Graphics3D::OMSetRenderTargets(1, m_deferredRTVs[DeferredResource::Deferred_Summarise].GetAddressOf(), m_depthBufferDSV.Get());
		Graphics3D::RSSetViewports(1, &m_viewport);

		// Bind States
		float blendFactor[4] = { 0 };
		Graphics3D::OMSetBlendState(m_commonStates->Additive(), blendFactor, 0xffffffff);
		Graphics3D::OMSetDepthStencilState(m_DSS_DepthNoneAndStencilRead.Get(), 1);
		Graphics3D::RSSetState(m_commonStates->CullCounterClockwise());

		// Bind Deferred Views
		ID3D11ShaderResourceView* srvs[DeferredResource::NrOfDeferredViews] = { nullptr };
		for (size_t i = 0; i < DeferredResource::NrOfDeferredViews; i++)
			srvs[i] = m_deferredSRVs[i].Get();
		Graphics3D::PSSetShaderResources(0, DeferredResource::NrOfDeferredViews, srvs);

		// Bind Vertex Data
		m_vbuffer_quad.bind(0);
		Graphics3D::IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

		// Bind Constant Buffers
		m_cbuffer_screenCoords.bindVS(0);
		m_cbuffer_screenSize.bindPS(0);
		m_cbuffer_spotlight.bindPS(2); // light
		m_cbuffer_volymetricLightSettings.bindPS(5);

		// Bins Shader
		m_shader_deferredCookieSpotlight_shadowMap.bindShadersAndLayout();

		// Set Sampler
		ID3D11SamplerState* samplers[] = { m_commonStates->PointClamp() };
		Graphics3D::PSSetSamplers(0, 1, samplers);

		// Draw spotlights with cookies
		float4x4 viewMat = getActiveCamera().getViewMatrix();
		float4x4 invTraViewMat = viewMat.Invert().Transpose();
		for (size_t x = 0; x < m_lightRectPasses.size(); x++)
		{
			for (size_t y = 0; y < m_lightRectPasses[x].size(); y++)
			{
				float4 uvRect = m_lightRectPasses[x][y];
				m_cbuffer_screenCoords.set(uvRect);
				m_cbuffer_screenCoords.updateBuffer();

				// Draw lights in rect
				for (size_t iLight = 0; iLight < m_spotlights.size(); iLight++)
				{
					float4 lightUVRect = m_spotlights_screenRect[iLight];
					bool insideChunk = (lightUVRect.x < uvRect.z&& lightUVRect.y < uvRect.w&& lightUVRect.z > uvRect.x&& lightUVRect.w > uvRect.y);
					bool correctTexture = (m_spotlights[iLight]->m_srv_lightCookie.Get() != nullptr);
					bool useShadowMap = m_useShadowMapping && m_spotlights[iLight]->m_useShadowMapping;
					if (insideChunk && correctTexture && useShadowMap)
					{
						// bind texture
						Graphics3D::PSSetShaderResources(10, 1, m_spotlights[iLight]->m_srv_lightCookie.GetAddressOf());
						Graphics3D::PSSetShaderResources(11, 1, m_spotlights[iLight]->m_srv_shadowMap.GetAddressOf());

						// Transform to view space
						SpotlightBufferData data = m_spotlights[iLight]->m_data;
						data.m_position = float3::Transform(data.m_position, viewMat);
						data.m_direction = float3::TransformNormal(data.m_direction, invTraViewMat);
						data.m_direction.Normalize();
						float3 lightUp = float3::TransformNormal(float3(0, 1, 0), invTraViewMat);
						lightUp.Normalize();
						data.viewMat = float4x4(DirectX::XMMatrixLookToLH(
							data.m_position,
							data.m_direction,
							lightUp)).Transpose();

						// Set buffers
						m_cbuffer_spotlight.set(data);
						m_cbuffer_spotlight.updateBuffer();
						Graphics3D::PSSetConstantBuffers(3, 1, m_spotlights[iLight]->m_camera.getConstantBuffer_CameraMatrices().GetAddressOf());
						Graphics3D::PSSetConstantBuffers(4, 1, m_spotlights[iLight]->m_camera.getConstantBuffer_CameraProjectionProperties().GetAddressOf());

						// Draw
						Graphics3D::Draw(6, 0);
					}
				}
			}
		}
	}
}

void Graphics::drawSpotlights_shadowMap_volymetric()
{
	// Bind BackBuffer, DepthBuffer and viewport
	Graphics3D::OMSetRenderTargets(1, m_deferredRTVs[DeferredResource::Deferred_VolumetricLight].GetAddressOf(), nullptr);
	D3D11_TEXTURE2D_DESC tex2D_desc = Graphics3D::getTexture2DDescription(m_deferredRTVs[DeferredResource::Deferred_VolumetricLight]);
	D3D11_VIEWPORT viewport;
	viewport.Width = (FLOAT)tex2D_desc.Width;
	viewport.Height = (FLOAT)tex2D_desc.Height;
	viewport.MinDepth = 0.0f;
	viewport.MaxDepth = 1.0f;
	viewport.TopLeftX = 0;
	viewport.TopLeftY = 0;
	Graphics3D::RSSetViewports(1, &viewport);

	// Bind States
	float blendFactor[4] = { 0 };
	Graphics3D::OMSetBlendState(m_commonStates->Additive(), blendFactor, 0xffffffff);
	Graphics3D::OMSetDepthStencilState(m_commonStates->DepthNone(), 1);
	Graphics3D::RSSetState(m_commonStates->CullCounterClockwise());

	// Bind Deferred Views
	Graphics3D::PSSetShaderResources(0, 1, m_deferredSRVs[DeferredResource::Deferred_ViewPosition].GetAddressOf());

	// Bind Vertex Data
	m_cbuffer_screenCoords.updateBuffer();
	m_vbuffer_quad.bind(0);
	Graphics3D::IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// Bind Constant Buffers
	m_cbuffer_screenCoords.bindVS(0);
	m_cbuffer_targetSize.set(float4((float)tex2D_desc.Width, (float)tex2D_desc.Height, 0, 0));
	m_cbuffer_targetSize.updateBuffer();
	m_cbuffer_targetSize.bindPS(0);
	m_cbuffer_spotlight.bindPS(2);
	m_cbuffer_volymetricLightSettings.bindPS(3);
	Graphics3D::PSSetConstantBuffers(6, 1, getActiveCamera().getConstantBuffer_CameraProjectionProperties().GetAddressOf());

	// Bind Shader
	m_shader_deferredSpotlight_volymetricLight_shadowMap.bindShadersAndLayout();

	// Set Sampler
	ID3D11SamplerState* samplers[] = { m_commonStates->PointClamp() };
	Graphics3D::PSSetSamplers(0, 1, samplers);

	// Draw spotlight volymetric light
	float4x4 viewMat = getActiveCamera().getViewMatrix();
	float4x4 invTraViewMat = viewMat.Invert().Transpose();
	for (size_t x = 0; x < m_lightRectPasses.size(); x++)
	{
		for (size_t y = 0; y < m_lightRectPasses[x].size(); y++)
		{
			float4 uvRect = m_lightRectPasses[x][y];
			m_cbuffer_screenCoords.set(uvRect);
			m_cbuffer_screenCoords.updateBuffer();

			// Draw lights in rect
			for (size_t iLight = 0; iLight < m_spotlights.size(); iLight++)
			{
				float4 lightUVRect = m_spotlights_screenRect[iLight];
				bool insideChunk = (lightUVRect.x < uvRect.z&& lightUVRect.y < uvRect.w&& lightUVRect.z > uvRect.x&& lightUVRect.w > uvRect.y);
				bool usingVolymetricLight = m_spotlights[iLight]->m_useVolymetricLight;
				bool useShadowMap = m_useShadowMapping && m_spotlights[iLight]->m_useShadowMapping;
				if (insideChunk && usingVolymetricLight && useShadowMap)
				{
					// bind texture
					Graphics3D::PSSetShaderResources(11, 1, m_spotlights[iLight]->m_srv_shadowMap.GetAddressOf());

					// Transform to view space
					SpotlightBufferData data = m_spotlights[iLight]->m_data;
					data.m_position = float3::Transform(data.m_position, viewMat);
					data.m_direction = float3::TransformNormal(data.m_direction, invTraViewMat);
					data.m_direction.Normalize();
					float3 lightUp = float3::TransformNormal(float3(0, 1, 0), invTraViewMat);
					lightUp.Normalize();
					data.viewMat = float4x4(DirectX::XMMatrixLookToLH(
						data.m_position,
						data.m_direction,
						lightUp)).Transpose();

					// Set buffers
					m_cbuffer_spotlight.set(data);
					m_cbuffer_spotlight.updateBuffer();
					Graphics3D::PSSetConstantBuffers(4, 1, m_spotlights[iLight]->m_camera.getConstantBuffer_CameraMatrices().GetAddressOf());
					Graphics3D::PSSetConstantBuffers(5, 1, m_spotlights[iLight]->m_camera.getConstantBuffer_CameraProjectionProperties().GetAddressOf());

					// Draw
					Graphics3D::Draw(6, 0);
				}
			}
		}
	}
}

void Graphics::setupShadowRendering()
{
	if (m_useShadowMapping)
	{
		for (size_t iLight = 0; iLight < m_spotlights.size(); iLight++)
		{
			if (m_spotlights[iLight]->m_useShadowMapping)
			{
				FrustumPlanes fp(m_spotlights[iLight]->m_camera.getBoundingFrustum());
				for (size_t iTree = 0; iTree < m_shadowRendering_octreeList.size(); iTree++)
				{
					std::vector<DrawableObject**> objects;
					FrustumPlanes localfp = fp;
					localfp.Transform(m_shadowRendering_octreeList[iTree]->m_matrix_renderingOrientation.Invert());
					m_shadowRendering_octreeList[iTree]->cullElements(localfp, objects);
					m_spotlights[iLight]->m_renderingInstances.reserve(objects.size());
					for (size_t iObj = 0; iObj < objects.size(); iObj++)
					{
						std::vector<std::shared_ptr<PipelineInstanceBase>> instances = (*objects[iObj])->getShadowInstances(m_shadowRendering_octreeList[iTree]->m_matrix_renderingOrientation);
						for (size_t iInstance = 0; iInstance < instances.size(); iInstance++)
							m_spotlights[iLight]->m_renderingInstances.push_back(instances[iInstance]);
					}
				}
			}
		}
	}
}

int comparePipelineInstance(const void* a, const void* b)
{
	float v1 = ((std::shared_ptr<PipelineInstance>*)a)->get()->m_sortFactor;
	float v2 = ((std::shared_ptr<PipelineInstance>*)b)->get()->m_sortFactor;
	if (v1 < v2)
		return -1; // less
	else if (v1 > v2)
		return 1; // greater
	return 0; // Equivalent
}

void Graphics::sortPipelineInstances(std::vector<std::shared_ptr<PipelineInstanceBase>>& instances)
{
	qsort(instances.data(),
		instances.size(),
		sizeof(std::shared_ptr<PipelineInstanceBase>), comparePipelineInstance);
}

void Graphics::newFrame()
{
	float4 blue(130.f / 255, 182.f / 255, 201.f / 255, 1);
	float4 brown(134.f / 255, 84.f / 255, 57.f / 255, 1);
	float4 darkBrown(45.f / 255, 36.f / 255, 36.f / 255, 1);
	clearRenderingResources(float4(0.0f));
}

void Graphics::newFrameBasic()
{
	float4 color = float4(0.2f, 0.4f, 0.4f, 1.0f);
	float clearColor[] = { color.x,color.y,color.z,color.w };
	Graphics3D::ClearRenderTargetView(m_backbufferRTV.Get(), clearColor);
}

void Graphics::present()
{
	lockDC();
	HRESULT hr = m_swapChain->Present(m_vsync ? 1 : 0, 0);
	if (FAILED(hr))
		ErrorLogger::logError("(Graphics::present) Present failed", hr);
	unlockDC();
}

void Graphics::setFogColor(float3 color)
{
	if (m_fogCbuffer.color != color)
	{
		m_fogCbuffer.color = color;
		m_fogCbuffer.updateBuffer();
		//m_cbuffer_volymetricLightSettings.fogColor = float4(color.x, color.y, color.z, 1.f);
		//m_cbuffer_volymetricLightSettings.updateBuffer();
	}
}

ConstantBuffer<ScanningProperties>& Graphics::getScanningPropertiesBuffer()
{
	return m_cbuffer_scannerProperties;
}

Graphics::~Graphics()
{
	/*removeFont(L"gogono-cocoa-mochi.regular.ttf");
	removeFont(L"blogger-sans.regular.ttf");
	removeFont(L"blok.heavy.ttf");
	removeFont(L"luckiest-guy.regular.ttf");
	removeFont(L"sofija.regular.ttf");*/

	freeImGui();
}

void Graphics::debugDraw_srv(const Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>& srv, float2 topLeftUV, float2 bottomRightUV)
{
	m_debugDrawSRVs.add(srv, topLeftUV, bottomRightUV);
}

void Graphics::pushOutlineRequest(std::shared_ptr<OutlineRequest> request)
{
	request->m_draw = true;
	if (!request->m_bound)
	{
		request->m_bound = true;
		m_outlineRequests.push_back(request);
	}
}

void Graphics::pushDrawableOctree(std::shared_ptr<DrawableOctree<DrawableObject*>> octree)
{
	octree->m_draw = true;
	if (!octree->m_bound)
	{
		octree->m_bound = true;
		m_shadowRendering_octreeList.push_back(octree);
	}
}

void Graphics::drawViewOnRenderTarget(const Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>& srv, Microsoft::WRL::ComPtr<ID3D11RenderTargetView>& rtv, float2 topLeftUV, float2 bottomRightUV)
{
	if (srv.Get() == nullptr)
	{
		ErrorLogger::log("(Graphics::drawViewOnRenderTarget) srv was empty");
		return; // empty view
	}

	// Bind Back buffer (exclude depth buffer)
	Graphics3D::OMSetRenderTargets(1, rtv.GetAddressOf(), NULL);

	// Bind default viewport
	D3D11_TEXTURE2D_DESC tex2D_desc = Graphics3D::getTexture2DDescription(rtv);
	D3D11_VIEWPORT viewport;
	viewport.Width = (FLOAT)tex2D_desc.Width;
	viewport.Height = (FLOAT)tex2D_desc.Height;
	viewport.MinDepth = 0.0f;
	viewport.MaxDepth = 1.0f;
	viewport.TopLeftX = 0;
	viewport.TopLeftY = 0;
	Graphics3D::RSSetViewports(1, &viewport);

	// Bind Shader
	m_shader_pasteSRV.bindShadersAndLayout();

	// Bind States
	float blendFactor[4] = { 0 };
	Graphics3D::OMSetBlendState(m_commonStates->Opaque(), blendFactor, 0xffffffff);
	Graphics3D::OMSetDepthStencilState(m_commonStates->DepthNone(), 1);
	Graphics3D::RSSetState(m_commonStates->CullCounterClockwise());

	// Bind vertex buffer and set primitive type
	m_vbuffer_quad.bind(0);
	Graphics3D::IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// Bind constant buffer (screen size)
	m_cbuffer_screenCoords.set(float4(topLeftUV.x, topLeftUV.y, bottomRightUV.x, bottomRightUV.y));
	m_cbuffer_screenCoords.updateBuffer();
	m_cbuffer_screenCoords.bindVS(0);

	// Bind SRV
	Graphics3D::PSSetShaderResources(0, 1, srv.GetAddressOf());

	// Set Sampler
	ID3D11SamplerState* samplers[] = { m_commonStates->LinearWrap() };
	Graphics3D::PSSetSamplers(0, 1, samplers);

	// Draw
	Graphics3D::Draw(6, 0);

}

void Graphics::drawViewOnRenderTarget_Additive(const Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>& srv, Microsoft::WRL::ComPtr<ID3D11RenderTargetView>& rtv, float2 topLeftUV, float2 bottomRightUV)
{
	if (srv.Get() == nullptr)
	{
		ErrorLogger::log("(Graphics::drawViewOnRenderTarget_Additive) srv was empty");
		return; // empty view
	}

	// Bind Back buffer (exclude depth buffer)
	Graphics3D::OMSetRenderTargets(1, rtv.GetAddressOf(), NULL);
	// Bind default viewport
	D3D11_TEXTURE2D_DESC tex2D_desc = Graphics3D::getTexture2DDescription(rtv);
	D3D11_VIEWPORT viewport;
	viewport.Width = (FLOAT)tex2D_desc.Width;
	viewport.Height = (FLOAT)tex2D_desc.Height;
	viewport.MinDepth = 0.0f;
	viewport.MaxDepth = 1.0f;
	viewport.TopLeftX = 0;
	viewport.TopLeftY = 0;
	Graphics3D::RSSetViewports(1, &viewport);

	// Bind Shader
	m_shader_pasteSRV.bindShadersAndLayout();

	// Bind States
	float blendFactor[4] = { 0 };
	Graphics3D::OMSetBlendState(m_commonStates->Additive(), blendFactor, 0xffffffff);
	Graphics3D::OMSetDepthStencilState(m_commonStates->DepthNone(), 1);
	Graphics3D::RSSetState(m_commonStates->CullCounterClockwise());

	// Bind vertex buffer and set primitive type
	m_vbuffer_quad.bind(0);
	Graphics3D::IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// Bind constant buffer (screen size)
	m_cbuffer_screenCoords.set(float4(topLeftUV.x, topLeftUV.y, bottomRightUV.x, bottomRightUV.y));
	m_cbuffer_screenCoords.updateBuffer();
	m_cbuffer_screenCoords.bindVS(0);

	// Bind SRV
	Graphics3D::PSSetShaderResources(0, 1, srv.GetAddressOf());

	// Set Sampler
	ID3D11SamplerState* samplers[] = { m_commonStates->LinearWrap() };
	Graphics3D::PSSetSamplers(0, 1, samplers);

	// Draw
	Graphics3D::Draw(6, 0);
}

void Graphics::setFxaaEnabled(bool state)
{
	m_enableFXAA = state;
}

bool Graphics::getFxaaEnabled() const
{
	return m_enableFXAA;
}

void Graphics::setVsyncEnabled(bool state)
{
	m_vsync = state;
}

bool Graphics::getVsyncEnabled() const
{
	return m_vsync;
}

void Graphics::setBloomEnabled(bool state)
{
	m_bloomEnabled = state;
}

bool Graphics::getBloomEnabled() const
{
	return m_bloomEnabled;
}

void Graphics::setVolymetricLight(bool state)
{
	m_drawVolymetricLight = state;
}

bool Graphics::getVolymetricLight() const
{
	return m_drawVolymetricLight;
}

void Graphics::setShadowMappingEnabled(bool state)
{
	m_useShadowMapping = state;
}

bool Graphics::getShadowMappingEnabled() const
{
	return m_useShadowMapping;
}

void Graphics::setSSAOquality(std::wstring setting)
{
	if (setting == L"OFF")
	{
		m_ssao.setEnabled(false);
		m_ssao.setRadius(0.0f);
		m_ssao.setRadius2(0.0f);
	}
	else if (setting == L"LOW")
	{
		m_ssao.setEnabled(true);
		m_ssao.setRadius(0.3f);
		m_ssao.setRadius2(0.0f);
	}
	else if (setting == L"HIGH")
	{
		m_ssao.setEnabled(true);
		m_ssao.setRadius(0.3f);
		m_ssao.setRadius2(3.0f);
	}
}

std::wstring Graphics::getSSAOquality() const
{
	std::wstring setting = L"";
	if (!m_ssao.isEnabled())
	{
		setting = L"OFF";
	}
	else if (m_ssao.getRadius2Setting() < 3.0)
	{
		setting = L"LOW";
	}
	else
	{
		setting = L"HIGH";
	}

	return setting;
}

void Graphics::setEditorBackgroundAndGrid(bool state)
{
	m_renderEditorBackgroundAndGrid = state;
}

void Graphics::setFov(float value)
{
	m_cameras[m_activeCamera].setProjection(value * 3.14159f / 180.0f,
		m_cameras[m_activeCamera].projectionProperties().m_aspectRatio,
		m_cameras[m_activeCamera].projectionProperties().m_nearPlane,
		m_cameras[m_activeCamera].projectionProperties().m_farPlane);
}

void Graphics::drawColoredRectangle(float2 uvBegin, float2 uvEnd, float4 color, bool additive)
{
	// Bind BackBuffer, DepthBuffer and viewport
	Graphics3D::OMSetRenderTargets(1, m_backbufferRTV.GetAddressOf(), m_depthBufferDSV.Get());
	Graphics3D::RSSetViewports(1, &m_viewport);

	// Bind States
	float blendFactor[4] = { 0 };
	if (additive)
		Graphics3D::OMSetBlendState(m_commonStates->Additive(), blendFactor, 0xffffffff);
	else
		Graphics3D::OMSetBlendState(m_commonStates->Opaque(), blendFactor, 0xffffffff);
	Graphics3D::OMSetDepthStencilState(m_commonStates->DepthNone(), 1);
	Graphics3D::RSSetState(m_commonStates->CullCounterClockwise());

	// Bind Shader
	m_shader_pasteColor.bindShadersAndLayout();

	// Bind Vertex Data
	m_vbuffer_quad.bind(0);
	Graphics3D::IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// Bind Constant Buffers
	m_cbuffer_screenCoords.set(float4(uvBegin.x, uvBegin.y, uvEnd.x, uvEnd.y));
	m_cbuffer_screenCoords.updateBuffer();
	m_cbuffer_screenCoords.bindVS(0);
	m_cbuffer_color.set(color);
	m_cbuffer_color.updateBuffer();
	m_cbuffer_color.bindPS(0);

	// Draw
	Graphics3D::Draw(6, 0);

}

void Graphics::createShaders()
{
	// MarchingCubes Material
	D3D11_INPUT_ELEMENT_DESC inputLayout_MarchingCubes[] = {
		{"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{"COLOR", 0, DXGI_FORMAT_R32G32B32_FLOAT, 1, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{"ROUGHNESS", 0, DXGI_FORMAT_R32_FLOAT, 1, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{"METALLICNESS", 0, DXGI_FORMAT_R32_FLOAT, 1, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_VERTEX_DATA, 0 }
	};

	m_shaderCollection[PipelineStateIdentifier::State_MarchingCubes].createShaders(
		"VertexShader_MarchingCube.hlsl", "", "PixelShader_MarchingCube.hlsl", inputLayout_MarchingCubes,
		ARRAYSIZE(inputLayout_MarchingCubes));

	m_shaderCollection[PipelineStateIdentifier::State_MarchingCubesMineral].createShaders(
		"VertexShader_MarchingCubeSimple.hlsl", "", "PixelShader_MarchingCubeMineral.hlsl", inputLayout_MarchingCubes,
		2);

	m_shaderCollection[PipelineStateIdentifier::State_MarchingCubeScanning].createShaders(
		"VertexShader_MarchingCubeSimple.hlsl", "", "PixelShader_Scanning.hlsl", inputLayout_MarchingCubes,
		2);

	D3D11_INPUT_ELEMENT_DESC inputLayout_Animation[] = {
		{"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{"DIFFUSE", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{"ROUGHNESS", 0, DXGI_FORMAT_R32_FLOAT, 1, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{"METALLICNESS", 0, DXGI_FORMAT_R32_FLOAT, 1, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{"EMISSION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_VERTEX_DATA, 0 },

		{"BONEINDEX", 0, DXGI_FORMAT_R32_SINT, 2, 0 , D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{"BONEINDEX", 1, DXGI_FORMAT_R32_SINT, 2, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{"BONEINDEX", 2, DXGI_FORMAT_R32_SINT, 2, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{"BONEINDEX", 3, DXGI_FORMAT_R32_SINT, 2, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_VERTEX_DATA, 0 },

		{"BONEWEIGHT", 0, DXGI_FORMAT_R32_FLOAT, 2, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{"BONEWEIGHT", 1, DXGI_FORMAT_R32_FLOAT, 2, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{"BONEWEIGHT", 2, DXGI_FORMAT_R32_FLOAT, 2, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{"BONEWEIGHT", 3, DXGI_FORMAT_R32_FLOAT, 2, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_VERTEX_DATA, 0 }
	};

	m_shaderCollection[PipelineStateIdentifier::State_Animation].createShaders(
		"VertexShader_Animation.hlsl", "", "PixelShader_Model.hlsl", inputLayout_Animation,
		ARRAYSIZE(inputLayout_Animation));
	m_shaderCollection[PipelineStateIdentifier::State_AnimationInViewspace].createShaders(
		"VertexShader_Animation.hlsl", "", "PixelShader_Model.hlsl", inputLayout_Animation,
		ARRAYSIZE(inputLayout_Animation));
	m_shaderCollection[PipelineStateIdentifier::State_AnimationScanning].createShaders(
		"VertexShader_Animation.hlsl", "", "PixelShader_ModelScanning.hlsl", inputLayout_Animation,
		ARRAYSIZE(inputLayout_Animation));

	// Model Material
	D3D11_INPUT_ELEMENT_DESC inputLayout_Model[] = {
		{"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{"DIFFUSE", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{"ROUGHNESS", 0, DXGI_FORMAT_R32_FLOAT, 1, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{"METALLICNESS", 0, DXGI_FORMAT_R32_FLOAT, 1, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{"EMISSION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_VERTEX_DATA, 0 },

		{"WORLD", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 2, 0 , D3D11_INPUT_PER_INSTANCE_DATA, 1 },
		{"WORLD", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 2, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_INSTANCE_DATA, 1 },
		{"WORLD", 2, DXGI_FORMAT_R32G32B32A32_FLOAT, 2, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_INSTANCE_DATA, 1 },
		{"WORLD", 3, DXGI_FORMAT_R32G32B32A32_FLOAT, 2, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_INSTANCE_DATA, 1 },
		{"INVTRAWORLD", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 2, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_INSTANCE_DATA, 1 },
		{"INVTRAWORLD", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 2, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_INSTANCE_DATA, 1 },
		{"INVTRAWORLD", 2, DXGI_FORMAT_R32G32B32A32_FLOAT, 2, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_INSTANCE_DATA, 1 },
		{"INVTRAWORLD", 3, DXGI_FORMAT_R32G32B32A32_FLOAT, 2, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_INSTANCE_DATA, 1 },
		{"COLOR", 0, DXGI_FORMAT_R32G32B32_FLOAT, 2, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_INSTANCE_DATA, 1 },
	};

	m_shaderCollection[PipelineStateIdentifier::State_Model].createShaders(
		"VertexShader_Model.hlsl", "", "PixelShader_Model.hlsl", inputLayout_Model,
		7);
	m_shaderCollection[PipelineStateIdentifier::State_ModelScanning].createShaders(
		"VertexShader_Model.hlsl", "", "PixelShader_ModelScanning.hlsl", inputLayout_Model,
		7);

	m_shaderCollection[PipelineStateIdentifier::State_PreOutline_Cropped].createShaders(
		"VertexShader_Model.hlsl", "", "", inputLayout_Model,
		7);
	m_shaderCollection[PipelineStateIdentifier::State_PreOutline_Filled].createShaders(
		"VertexShader_Model.hlsl", "", "", inputLayout_Model,
		7);
	m_shaderCollection[PipelineStateIdentifier::State_PreAnimatedOutline_Cropped].createShaders(
		"VertexShader_Animation.hlsl", "", "", inputLayout_Animation,
		ARRAYSIZE(inputLayout_Animation));
	m_shaderCollection[PipelineStateIdentifier::State_PreAnimatedOutline_Filled].createShaders(
		"VertexShader_Animation.hlsl", "", "", inputLayout_Animation,
		ARRAYSIZE(inputLayout_Animation));

	m_shaderCollection[PipelineStateIdentifier::State_Outline_DepthOn].createShaders(
		"VertexShader_Model.hlsl", "GeometryShader_Outline.hlsl", "PixelShader_pasteColor.hlsl", inputLayout_Model,
		7);
	m_shaderCollection[PipelineStateIdentifier::State_Outline_DepthOff].createShaders(
		"VertexShader_Model.hlsl", "GeometryShader_Outline.hlsl", "PixelShader_pasteColor.hlsl", inputLayout_Model,
		7);
	m_shaderCollection[PipelineStateIdentifier::State_AnimatedOutline_DepthOn].createShaders(
		"VertexShader_Animation.hlsl", "GeometryShader_Outline.hlsl", "PixelShader_pasteColor.hlsl", inputLayout_Animation,
		ARRAYSIZE(inputLayout_Animation));
	m_shaderCollection[PipelineStateIdentifier::State_AnimatedOutline_DepthOff].createShaders(
		"VertexShader_Animation.hlsl", "GeometryShader_Outline.hlsl", "PixelShader_pasteColor.hlsl", inputLayout_Animation,
		ARRAYSIZE(inputLayout_Animation));

	m_shaderCollection[PipelineStateIdentifier::State_ModelInViewspace].createShaders(
		"VertexShader_Model.hlsl", "", "PixelShader_Model.hlsl", inputLayout_Model,
		7);

	// Model Instancing
	m_shaderCollection[PipelineStateIdentifier::State_ModelInstancing].createShaders(
		"VertexShader_ModelInstancing.hlsl", "", "PixelShader_ModelInstancing.hlsl", inputLayout_Model,
		ARRAYSIZE(inputLayout_Model));

	// Line 
	D3D11_INPUT_ELEMENT_DESC inputLayout_lines[] = {
		{"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{"COLOR", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_VERTEX_DATA, 0 }
	};
	m_shaderCollection[PipelineStateIdentifier::State_LineBatch].createShaders(
		"VertexShader_lines.hlsl", "", "PixelShader_lines.hlsl", inputLayout_lines,
		ARRAYSIZE(inputLayout_lines));

	// Paste SRV
	D3D11_INPUT_ELEMENT_DESC inputLayout_pasteSRV[] = {
		{ "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0 }
	};
	m_shaderCollection[PipelineStateIdentifier::State_PasteSRV].createShaders(
		"VertexShader_quad.hlsl", "", "PixelShader_pasteSRV.hlsl", inputLayout_pasteSRV,
		ARRAYSIZE(inputLayout_pasteSRV));


	// SSAO
	m_shaderCollection[PipelineStateIdentifier::State_SSAO].createShaders(
		"VertexShader_quad.hlsl", "", "PixelShader_deferred_ssao.hlsl", inputLayout_pasteSRV,
		ARRAYSIZE(inputLayout_pasteSRV));

	// Copy texture
	m_shaderCollection[PipelineStateIdentifier::State_CopyDepth].createShaders(
		"VertexShader_quad.hlsl", "", "PixelShader_deferred_copyDepth.hlsl", inputLayout_pasteSRV,
		ARRAYSIZE(inputLayout_pasteSRV));

	// Fog
	m_shaderCollection[PipelineStateIdentifier::State_Fog].createShaders(
		"VertexShader_quad.hlsl", "", "PixelShader_deferred_addFog.hlsl", inputLayout_pasteSRV,
		ARRAYSIZE(inputLayout_pasteSRV));

	// Editor Background
	m_shaderCollection[PipelineStateIdentifier::State_EditorBackground].createShaders(
		"VertexShader_quad.hlsl", "", "PixelShader_editorBackground.hlsl", inputLayout_pasteSRV,
		ARRAYSIZE(inputLayout_pasteSRV));
	m_shaderCollection[PipelineStateIdentifier::State_EditorGrid].createShaders(
		"VertexShader_quad.hlsl", "", "PixelShader_editorGrid.hlsl", inputLayout_pasteSRV,
		ARRAYSIZE(inputLayout_pasteSRV));

	// Particles
	D3D11_INPUT_ELEMENT_DESC inputLayout_particles[] = {
		{"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{"DIFFUSE", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{"ROUGHNESS", 0, DXGI_FORMAT_R32_FLOAT, 1, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{"METALLICNESS", 0, DXGI_FORMAT_R32_FLOAT, 1, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{"EMISSION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_VERTEX_DATA, 0 },

		{"WORLD", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 2, 0 , D3D11_INPUT_PER_INSTANCE_DATA, 1 },
		{"WORLD", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 2, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_INSTANCE_DATA, 1 },
		{"WORLD", 2, DXGI_FORMAT_R32G32B32A32_FLOAT, 2, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_INSTANCE_DATA, 1 },
		{"WORLD", 3, DXGI_FORMAT_R32G32B32A32_FLOAT, 2, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_INSTANCE_DATA, 1 },
		{"COLOR", 0, DXGI_FORMAT_R32G32B32_FLOAT, 2, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_INSTANCE_DATA, 1 }
	};
	m_shaderCollection[PipelineStateIdentifier::State_Particles].createShaders(
		"VertexShader_Particles.hlsl", "", "PixelShader_Particles.hlsl", inputLayout_particles,
		ARRAYSIZE(inputLayout_particles));

	// Minerals
	m_shaderCollection[PipelineStateIdentifier::State_Mineral].createShaders(
		"VertexShader_mineral.hlsl", "", "PixelShader_mineral.hlsl", inputLayout_Model,
		7);

	// Terrain Mineral
	m_shaderCollection[PipelineStateIdentifier::State_TerrainMineralAmbient].createShaders(
		"VertexShader_quad.hlsl", "", "PixelShader_TerrainMineral_Ambient.hlsl", inputLayout_pasteSRV,
		ARRAYSIZE(inputLayout_pasteSRV));
	m_shaderCollection[PipelineStateIdentifier::State_TerrainMineralPointLights].createShaders(
		"VertexShader_quad.hlsl", "", "PixelShader_TerrainMineral_PointLights.hlsl", inputLayout_pasteSRV,
		ARRAYSIZE(inputLayout_pasteSRV));
	m_shaderCollection[PipelineStateIdentifier::State_TerrainMineralSpotlights].createShaders(
		"VertexShader_quad.hlsl", "", "PixelShader_TerrainMineral_Spotlights.hlsl", inputLayout_pasteSRV,
		ARRAYSIZE(inputLayout_pasteSRV));
	m_shaderCollection[PipelineStateIdentifier::State_TerrainMineralSpotlightsWithCookie].createShaders(
		"VertexShader_quad.hlsl", "", "PixelShader_TerrainMineral_SpotlightsWithCookie.hlsl", inputLayout_pasteSRV,
		ARRAYSIZE(inputLayout_pasteSRV));
}

void Graphics::updatePipelineStates()
{
	// reset states
	clearPipelineStates();

	// set shaders
	for (size_t i = 0; i < PipelineStateIdentifier::NrOfStates; i++)
		m_pipelineStates[i].setShader(m_shaderCollection[i]);

	PipelineStateIdentifier id;
	PipelineState* state = nullptr;

	// MarchingCube State
	id = PipelineStateIdentifier::State_MarchingCubes;
	state = &m_pipelineStates[id];
	{
		// Render View
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Albedo]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Normal]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Roughness]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Metallicness]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Emission]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_ViewPosition]);
		// Depth View
		state->setDepthStencilView(m_depthBufferDSV);
		// Viewport
		state->setViewport(m_viewport);
		// States
		state->m_blendStateResource.blendState = m_commonStates->Opaque();
		state->m_rasterizerState = m_commonStates->CullCounterClockwise();
		state->m_depthState = m_DSS_DepthDefaultAndStencilWrite.Get();
		// Shader
		state->setShader(m_shaderCollection[id]);
		// Topology
		state->setPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		// ConstantBuffers
		state->setConstantBuffer(1, m_cameras[m_activeCamera].getConstantBuffer_CameraMatrices(), PipelineStage::Stage_Vertex);
		state->setConstantBuffer(1, m_cameras[m_activeCamera].getConstantBuffer_CameraMatrices(), PipelineStage::Stage_Geometry);
	}

	// MarchingCubeMineral State
	id = PipelineStateIdentifier::State_MarchingCubesMineral;
	state = &m_pipelineStates[id];
	{
		// Render View
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_WorldPosition]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_WorldNormal]);
		// Depth View
		state->setDepthStencilView(m_depthBufferDSV);
		// Viewport
		state->setViewport(m_viewport);
		// States
		state->m_blendStateResource.blendState = m_commonStates->Opaque();
		state->m_rasterizerState = m_commonStates->CullCounterClockwise();
		state->m_depthState = m_DSS_DepthDefaultAndStencilWrite.Get();
		state->setStencilRef(2); // write second bit
		// Shader
		state->setShader(m_shaderCollection[id]);
		// Sampler
		state->setSamplerState(0, m_commonStates->PointClamp(), PipelineStage::Stage_Fragment);
		// Topology
		state->setPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		// Shader Resource Views
		// ...
		// ConstantBuffers
		state->setConstantBuffer(1, m_cameras[m_activeCamera].getConstantBuffer_CameraMatrices(), PipelineStage::Stage_Vertex);
	}

	// MarchingCube Scanning
	id = PipelineStateIdentifier::State_MarchingCubeScanning;
	state = &m_pipelineStates[id];
	{
		// Render View
		//state->addRenderTargetView(m_backbufferRTV);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Summarise]);
		// Depth View
		// ...
		// Viewport
		state->setViewport(m_viewport);
		// States
		state->m_blendStateResource.blendState = m_commonStates->Additive();
		state->m_rasterizerState = m_commonStates->CullCounterClockwise();
		state->m_depthState = m_commonStates->DepthNone();
		// Shader
		state->setShader(m_shaderCollection[id]);
		// Topology
		state->setPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		// ConstantBuffers
		state->setConstantBuffer(1, m_cameras[m_activeCamera].getConstantBuffer_CameraMatrices(), PipelineStage::Stage_Vertex);
		state->setConstantBuffer(1, m_cbuffer_scannerProperties, PipelineStage::Stage_Fragment);
	}

	// Model State
	id = PipelineStateIdentifier::State_Model;
	state = &m_pipelineStates[id];
	{
		// Render View
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Albedo]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Normal]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Roughness]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Metallicness]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Emission]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_ViewPosition]);
		// Depth View
		state->setDepthStencilView(m_depthBufferDSV);
		// Viewport
		state->setViewport(m_viewport);
		// States
		state->m_blendStateResource.blendState = m_commonStates->Opaque();
		state->m_rasterizerState = m_commonStates->CullCounterClockwise();
		state->m_depthState = m_DSS_DepthDefaultAndStencilWrite.Get();
		// Shader
		state->setShader(m_shaderCollection[id]);
		// Topology
		state->setPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		// ConstantBuffers
		state->setConstantBuffer(1, m_cameras[m_activeCamera].getConstantBuffer_CameraMatrices(), PipelineStage::Stage_Vertex);
	}

	// Model Scanning State
	id = PipelineStateIdentifier::State_ModelScanning;
	state = &m_pipelineStates[id];
	{
		// Render View
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Summarise]);
		// Depth View
		// ...
		// Viewport
		state->setViewport(m_viewport);
		// States
		state->m_blendStateResource.blendState = m_commonStates->Additive();
		state->m_rasterizerState = m_commonStates->CullCounterClockwise();
		state->m_depthState = m_commonStates->DepthNone();
		// Shader
		state->setShader(m_shaderCollection[id]);
		// Topology
		state->setPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		// ConstantBuffers
		state->setConstantBuffer(1, m_cameras[m_activeCamera].getConstantBuffer_CameraMatrices(), PipelineStage::Stage_Vertex);
		state->setConstantBuffer(1, m_cbuffer_scannerProperties, PipelineStage::Stage_Fragment);
	}

	// Model In Viewspace state
	id = PipelineStateIdentifier::State_ModelInViewspace;
	state = &m_pipelineStates[id];
	{
		// Render View
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Albedo]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Normal]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Roughness]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Metallicness]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Emission]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_ViewPosition]);
		// Depth View
		state->setDepthStencilView(m_DSV_viewspace);
		// Viewport
		state->setViewport(m_viewport);
		// States
		state->m_blendStateResource.blendState = m_commonStates->Opaque();
		state->m_rasterizerState = m_commonStates->CullCounterClockwise();
		state->m_depthState = m_DSS_DepthDefaultAndStencilWrite.Get();
		// Shader
		state->setShader(m_shaderCollection[id]);
		// Topology
		state->setPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		// ConstantBuffers
		state->setConstantBuffer(1, m_cameras[m_activeCamera].getConstantBuffer_CameraMatrices(), PipelineStage::Stage_Vertex);
	}

	// Model Instancing State
	id = PipelineStateIdentifier::State_ModelInstancing;
	state = &m_pipelineStates[id];
	{
		// Render View
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Albedo]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Normal]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Roughness]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Metallicness]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Emission]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_ViewPosition]);
		// Depth View
		state->setDepthStencilView(m_depthBufferDSV);
		// Viewport
		state->setViewport(m_viewport);
		// States
		state->m_blendStateResource.blendState = m_commonStates->Opaque();
		state->m_rasterizerState = m_commonStates->CullCounterClockwise();
		state->m_depthState = m_DSS_DepthDefaultAndStencilWrite.Get();
		// Shader
		state->setShader(m_shaderCollection[id]);
		// Topology
		state->setPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

		// ConstantBuffers
		state->setConstantBuffer(1, m_cameras[m_activeCamera].getConstantBuffer_CameraMatrices(), PipelineStage::Stage_Vertex);
	}

	// LineBatch State
	id = PipelineStateIdentifier::State_LineBatch;
	state = &m_pipelineStates[id];
	{
		// Render View
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Summarise]);
		// Depth View
		state->setDepthStencilView(m_depthBufferDSV);
		// Viewport
		state->setViewport(m_viewport);
		// States
		state->m_blendStateResource.blendState = m_commonStates->Opaque();
		state->m_rasterizerState = m_commonStates->CullCounterClockwise();
		state->m_depthState = m_commonStates->DepthDefault();
		// Shader
		state->setShader(m_shaderCollection[id]);
		// Topology
		state->setPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);
		// ConstantBuffers
		state->setConstantBuffer(1, m_cameras[m_activeCamera].getConstantBuffer_CameraMatrices(), PipelineStage::Stage_Vertex);
		state->setConstantBuffer(0, m_cameras[m_activeCamera].getConstantBuffer_CameraProperties(), PipelineStage::Stage_Fragment);
	}

	// Paste SRV State
	id = PipelineStateIdentifier::State_PasteSRV;
	state = &m_pipelineStates[id];
	{
		// Render View
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Summarise]);
		// Viewport
		state->setViewport(m_viewport);
		// States
		state->m_blendStateResource.blendState = m_commonStates->Opaque();
		state->m_rasterizerState = m_commonStates->CullCounterClockwise();
		state->m_depthState = m_commonStates->DepthNone();
		// Shader
		state->setShader(m_shaderCollection[id]);
		// Topology
		state->setPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		// ConstantBuffers
		// ...
	}

	// Particles State
	id = PipelineStateIdentifier::State_Particles;
	state = &m_pipelineStates[id];
	{
		// Render View
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Albedo]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Normal]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Roughness]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Metallicness]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Emission]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_ViewPosition]);
		// Depth View
		state->setDepthStencilView(m_depthBufferDSV);
		// Viewport
		state->setViewport(m_viewport);
		// States
		state->m_blendStateResource.blendState = m_commonStates->Opaque();
		state->m_rasterizerState = m_commonStates->CullCounterClockwise();
		state->m_depthState = m_DSS_DepthDefaultAndStencilWrite.Get();
		// Shader
		state->setShader(m_shaderCollection[id]);
		// Topology
		state->setPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		// ConstantBuffers
		state->setConstantBuffer(1, m_cameras[m_activeCamera].getConstantBuffer_CameraMatrices(), PipelineStage::Stage_Vertex);
	}

	// Pre Outline state (cropped)
	id = PipelineStateIdentifier::State_PreOutline_Cropped;
	state = &m_pipelineStates[id];
	{
		// Render View
		//state->addRenderTargetView(m_backbufferRTV);
		// Depth View
		state->setDepthStencilView(m_depthBufferDSV);
		// Viewport
		state->setViewport(m_viewport);
		// States
		state->m_blendStateResource.blendState = m_commonStates->Opaque();
		state->m_rasterizerState = m_commonStates->CullCounterClockwise();
		state->m_depthState = m_DSS_PreOutline_Cropped.Get();
		// Shader
		state->setShader(m_shaderCollection[id]);
		// Topology
		state->setPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		// ConstantBuffers
		state->setConstantBuffer(1, m_cameras[m_activeCamera].getConstantBuffer_CameraMatrices(), PipelineStage::Stage_Vertex);
	}

	// Pre Outline state (Filled)
	id = PipelineStateIdentifier::State_PreOutline_Filled;
	state = &m_pipelineStates[id];
	{
		// Render View
		//state->addRenderTargetView(m_backbufferRTV);
		// Depth View
		state->setDepthStencilView(m_depthBufferDSV);
		// Viewport
		state->setViewport(m_viewport);
		// States
		state->m_blendStateResource.blendState = m_commonStates->Opaque();
		state->m_rasterizerState = m_commonStates->CullCounterClockwise();
		state->m_depthState = m_DSS_PreOutline_Filled.Get();
		// Shader
		state->setShader(m_shaderCollection[id]);
		// Topology
		state->setPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		// ConstantBuffers
		state->setConstantBuffer(1, m_cameras[m_activeCamera].getConstantBuffer_CameraMatrices(), PipelineStage::Stage_Vertex);
	}

	// Outline state (DepthOn)
	id = PipelineStateIdentifier::State_Outline_DepthOn;
	state = &m_pipelineStates[id];
	{
		// Render View
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Summarise]);
		// Depth View
		state->setDepthStencilView(m_depthBufferDSV);
		// Viewport
		state->setViewport(m_viewport);
		// States
		state->m_blendStateResource.blendState = m_commonStates->Additive();
		state->m_rasterizerState = m_commonStates->CullNone();
		state->m_depthState = m_DSS_Outline_DepthOn.Get();
		// Shader
		state->setShader(m_shaderCollection[id]);
		// Topology
		state->setPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		// ConstantBuffers
		state->setConstantBuffer(1, m_cameras[m_activeCamera].getConstantBuffer_CameraMatrices(), PipelineStage::Stage_Vertex);
		state->setConstantBuffer(3, m_cbuffer_screenSize, PipelineStage::Stage_Geometry);
	}

	// Outline state (Depth Off)
	id = PipelineStateIdentifier::State_Outline_DepthOff;
	state = &m_pipelineStates[id];
	{
		// Render View
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Summarise]);
		// Depth View
		state->setDepthStencilView(m_depthBufferDSV);
		// Viewport
		state->setViewport(m_viewport);
		// States
		state->m_blendStateResource.blendState = m_commonStates->Additive();
		state->m_rasterizerState = m_commonStates->CullNone();
		state->m_depthState = m_DSS_Outline_DepthOff.Get();
		// Shader
		state->setShader(m_shaderCollection[id]);
		// Topology
		state->setPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		// ConstantBuffers
		state->setConstantBuffer(1, m_cameras[m_activeCamera].getConstantBuffer_CameraMatrices(), PipelineStage::Stage_Vertex);
		state->setConstantBuffer(3, m_cbuffer_screenSize, PipelineStage::Stage_Geometry);
	}

	// Pre Animated Outline state (cropped)
	id = PipelineStateIdentifier::State_PreAnimatedOutline_Cropped;
	state = &m_pipelineStates[id];
	{
		// Render View
		//state->addRenderTargetView(m_backbufferRTV);
		// Depth View
		state->setDepthStencilView(m_depthBufferDSV);
		// Viewport
		state->setViewport(m_viewport);
		// States
		state->m_blendStateResource.blendState = m_commonStates->Opaque();
		state->m_rasterizerState = m_commonStates->CullCounterClockwise();
		state->m_depthState = m_DSS_PreOutline_Cropped.Get();
		// Shader
		state->setShader(m_shaderCollection[id]);
		// Topology
		state->setPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		// ConstantBuffers
		state->setConstantBuffer(1, m_cameras[m_activeCamera].getConstantBuffer_CameraMatrices(), PipelineStage::Stage_Vertex);
	}

	// Pre Animated Outline state (Filled)
	id = PipelineStateIdentifier::State_PreAnimatedOutline_Filled;
	state = &m_pipelineStates[id];
	{
		// Render View
		//state->addRenderTargetView(m_backbufferRTV);
		// Depth View
		state->setDepthStencilView(m_depthBufferDSV);
		// Viewport
		state->setViewport(m_viewport);
		// States
		state->m_blendStateResource.blendState = m_commonStates->Opaque();
		state->m_rasterizerState = m_commonStates->CullCounterClockwise();
		state->m_depthState = m_DSS_PreOutline_Filled.Get();
		// Shader
		state->setShader(m_shaderCollection[id]);
		// Topology
		state->setPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		// ConstantBuffers
		state->setConstantBuffer(1, m_cameras[m_activeCamera].getConstantBuffer_CameraMatrices(), PipelineStage::Stage_Vertex);
	}

	// Animated Outline state (DepthOn)
	id = PipelineStateIdentifier::State_AnimatedOutline_DepthOn;
	state = &m_pipelineStates[id];
	{
		// Render View
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Summarise]);
		// Depth View
		state->setDepthStencilView(m_depthBufferDSV);
		// Viewport
		state->setViewport(m_viewport);
		// States
		state->m_blendStateResource.blendState = m_commonStates->Additive();
		state->m_rasterizerState = m_commonStates->CullNone();
		state->m_depthState = m_DSS_Outline_DepthOn.Get();
		// Shader
		state->setShader(m_shaderCollection[id]);
		// Topology
		state->setPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		// ConstantBuffers
		state->setConstantBuffer(1, m_cameras[m_activeCamera].getConstantBuffer_CameraMatrices(), PipelineStage::Stage_Vertex);
		state->setConstantBuffer(3, m_cbuffer_screenSize, PipelineStage::Stage_Geometry);
	}

	// Animated Outline state (Depth Off)
	id = PipelineStateIdentifier::State_AnimatedOutline_DepthOff;
	state = &m_pipelineStates[id];
	{
		// Render View
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Summarise]);
		// Depth View
		state->setDepthStencilView(m_depthBufferDSV);
		// Viewport
		state->setViewport(m_viewport);
		// States
		state->m_blendStateResource.blendState = m_commonStates->Additive();
		state->m_rasterizerState = m_commonStates->CullNone();
		state->m_depthState = m_DSS_Outline_DepthOff.Get();
		// Shader
		state->setShader(m_shaderCollection[id]);
		// Topology
		state->setPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		// ConstantBuffers
		state->setConstantBuffer(1, m_cameras[m_activeCamera].getConstantBuffer_CameraMatrices(), PipelineStage::Stage_Vertex);
		state->setConstantBuffer(3, m_cbuffer_screenSize, PipelineStage::Stage_Geometry);
	}

	// Mineral State
	id = PipelineStateIdentifier::State_Mineral;
	state = &m_pipelineStates[id];
	{
		// Render Views
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Summarise]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Albedo]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Normal]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Roughness]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Metallicness]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Emission]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_ViewPosition]);
		state->setDepthStencilView(m_depthBufferDSV);
		// Viewport
		state->setViewport(m_viewport);
		// States
		state->m_blendStateResource.blendState = m_commonStates->Opaque();
		state->m_rasterizerState = m_commonStates->CullCounterClockwise();
		state->m_depthState = m_DSS_DepthDefaultAndStencilWrite.Get();
		// Shaders
		state->setShader(m_shaderCollection[id]);
		// Sampler
		state->setSamplerState(0, m_commonStates->PointClamp(), PipelineStage::Stage_Fragment);
		// Topology
		state->setPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		// Resource Views
		state->setShaderResourceView(0, m_deferredSRVs[Deferred_Refraction], PipelineStage::Stage_Fragment);
		state->setShaderResourceView(1, m_deferredSRVs[Deferred_SmallDepth], PipelineStage::Stage_Fragment);
		// ConstantBuffers
		state->setConstantBuffer(1, m_cameras[m_activeCamera].getConstantBuffer_CameraMatrices(), PipelineStage::Stage_Vertex);
		state->setConstantBuffer(0, m_cbuffer_screenSize, PipelineStage::Stage_Fragment);
		state->setConstantBuffer(3, m_cbuffer_volymetricLightSettings, PipelineStage::Stage_Fragment);
		state->setConstantBuffer(4, m_cameras[m_activeCamera].getConstantBuffer_CameraProjectionProperties(), PipelineStage::Stage_Fragment);
	}

	// Animation State
	id = PipelineStateIdentifier::State_Animation;
	state = &m_pipelineStates[id];
	{
		// Render View
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Albedo]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Normal]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Roughness]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Metallicness]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Emission]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_ViewPosition]);
		// Depth View
		state->setDepthStencilView(m_depthBufferDSV);
		// Viewport
		state->setViewport(m_viewport);
		// States
		state->m_blendStateResource.blendState = m_commonStates->Opaque();
		state->m_rasterizerState = m_commonStates->CullCounterClockwise();
		state->m_depthState = m_DSS_DepthDefaultAndStencilWrite.Get();
		// Shader
		state->setShader(m_shaderCollection[id]);
		// Topology
		state->setPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		// ConstantBuffers
		state->setConstantBuffer(1, m_cameras[m_activeCamera].getConstantBuffer_CameraMatrices(), PipelineStage::Stage_Vertex);
	}

	// Animation State in viewspace
	id = PipelineStateIdentifier::State_AnimationInViewspace;
	state = &m_pipelineStates[id];
	{
		// Render View
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Albedo]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Normal]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Roughness]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Metallicness]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Emission]);
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_ViewPosition]);
		// Depth View
		state->setDepthStencilView(m_DSV_viewspace);
		// Viewport
		state->setViewport(m_viewport);
		// States
		state->m_blendStateResource.blendState = m_commonStates->Opaque();
		state->m_rasterizerState = m_commonStates->CullCounterClockwise();
		state->m_depthState = m_DSS_DepthDefaultAndStencilWrite.Get();
		// Shader
		state->setShader(m_shaderCollection[id]);
		// Topology
		state->setPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		// ConstantBuffers
		state->setConstantBuffer(1, m_cameras[m_activeCamera].getConstantBuffer_CameraMatrices(), PipelineStage::Stage_Vertex);
	}

	// Animation State
	id = PipelineStateIdentifier::State_AnimationScanning;
	state = &m_pipelineStates[id];
	{
		// Render View
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Summarise]);
		// Depth View
		// ...
		// Viewport
		state->setViewport(m_viewport);
		// States
		state->m_blendStateResource.blendState = m_commonStates->Additive();
		state->m_rasterizerState = m_commonStates->CullCounterClockwise();
		state->m_depthState = m_commonStates->DepthNone();
		// Shader
		state->setShader(m_shaderCollection[id]);
		// Topology
		state->setPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		// ConstantBuffers
		state->setConstantBuffer(1, m_cameras[m_activeCamera].getConstantBuffer_CameraMatrices(), PipelineStage::Stage_Vertex);
		state->setConstantBuffer(1, m_cbuffer_scannerProperties, PipelineStage::Stage_Fragment);
	}

	// Terrain Mineral Ambient State
	id = PipelineStateIdentifier::State_TerrainMineralAmbient;
	state = &m_pipelineStates[id];
	{
		// Render View
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Summarise]);
		// Depth View
		state->setDepthStencilView(m_depthBufferDSV);
		// Viewport
		state->setViewport(m_viewport);
		// States
		state->m_blendStateResource.blendState = m_commonStates->Opaque();
		state->m_rasterizerState = m_commonStates->CullCounterClockwise();
		state->m_depthState = m_DSS_DepthNoneAndStencilRead;
		state->setStencilRef(2); // read only second bit
		// Shader
		state->setShader(m_shaderCollection[id]);
		// Sampler
		state->setSamplerState(0, m_commonStates->PointClamp(), PipelineStage::Stage_Fragment);
		// Topology
		state->setPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		// Shader Resource Views
		state->setShaderResourceView(0, m_deferredSRVs[DeferredResource::Deferred_WorldPosition], PipelineStage::Stage_Fragment);
		state->setShaderResourceView(1, m_deferredSRVs[DeferredResource::Deferred_WorldNormal], PipelineStage::Stage_Fragment);
		state->setShaderResourceView(2, m_deferredSRVs[DeferredResource::Deferred_AmbientOcclusionBlurred], PipelineStage::Stage_Fragment);
		// ConstantBuffers
		// vertex shader slot 0: screen coord buffer
		state->setConstantBuffer(3, m_cbuffer_volymetricLightSettings, PipelineStage::Stage_Fragment);
		state->setConstantBuffer(4, m_cameras[m_activeCamera].getConstantBuffer_CameraProperties(), PipelineStage::Stage_Fragment);
		state->setConstantBuffer(5, m_cbuffer_terrainMineralProperties, PipelineStage::Stage_Fragment);
		state->setConstantBuffer(6, m_cbuffer_ambient, PipelineStage::Stage_Fragment);
	}

	// Terrain Mineral Pointlight State
	id = PipelineStateIdentifier::State_TerrainMineralPointLights;
	state = &m_pipelineStates[id];
	{
		// Render View
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Summarise]);
		// Depth View
		state->setDepthStencilView(m_depthBufferDSV);
		// Viewport
		state->setViewport(m_viewport);
		// States
		state->m_blendStateResource.blendState = m_commonStates->Additive();
		state->m_rasterizerState = m_commonStates->CullCounterClockwise();
		state->m_depthState = m_DSS_DepthNoneAndStencilRead.Get();
		state->setStencilRef(2); // read only second bit
		// Shader
		state->setShader(m_shaderCollection[id]);
		// Sampler
		state->setSamplerState(0, m_commonStates->PointClamp(), PipelineStage::Stage_Fragment);
		// Topology
		state->setPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		// Shader Resource Views
		state->setShaderResourceView(0, m_deferredSRVs[DeferredResource::Deferred_WorldPosition], PipelineStage::Stage_Fragment);
		state->setShaderResourceView(1, m_deferredSRVs[DeferredResource::Deferred_WorldNormal], PipelineStage::Stage_Fragment);
		// ConstantBuffers
		state->setConstantBuffer(0, m_cbuffer_screenSize, PipelineStage::Stage_Fragment);
		state->setConstantBuffer(2, m_cbuffer_lightBatch, PipelineStage::Stage_Fragment);
		state->setConstantBuffer(3, m_cbuffer_volymetricLightSettings, PipelineStage::Stage_Fragment);
		state->setConstantBuffer(4, m_cameras[m_activeCamera].getConstantBuffer_CameraProperties(), PipelineStage::Stage_Fragment);
		state->setConstantBuffer(5, m_cbuffer_terrainMineralProperties, PipelineStage::Stage_Fragment);
	}

	// Terrain Mineral Spotlight State
	id = PipelineStateIdentifier::State_TerrainMineralSpotlights;
	state = &m_pipelineStates[id];
	{
		// Render View
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Summarise]);
		// Depth View
		state->setDepthStencilView(m_depthBufferDSV);
		// Viewport
		state->setViewport(m_viewport);
		// States
		state->m_blendStateResource.blendState = m_commonStates->Additive();
		state->m_rasterizerState = m_commonStates->CullCounterClockwise();
		state->m_depthState = m_DSS_DepthNoneAndStencilRead.Get();
		state->setStencilRef(2); // read only second bit
		// Shader
		state->setShader(m_shaderCollection[id]);
		// Sampler
		state->setSamplerState(0, m_commonStates->PointClamp(), PipelineStage::Stage_Fragment);
		// Topology
		state->setPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		// Shader Resource Views
		state->setShaderResourceView(0, m_deferredSRVs[DeferredResource::Deferred_WorldPosition], PipelineStage::Stage_Fragment);
		state->setShaderResourceView(1, m_deferredSRVs[DeferredResource::Deferred_WorldNormal], PipelineStage::Stage_Fragment);
		// ConstantBuffers
		state->setConstantBuffer(0, m_cbuffer_screenSize, PipelineStage::Stage_Fragment);
		state->setConstantBuffer(2, m_cbuffer_spotlightBatch, PipelineStage::Stage_Fragment);
		state->setConstantBuffer(3, m_cbuffer_volymetricLightSettings, PipelineStage::Stage_Fragment);
		state->setConstantBuffer(4, m_cameras[m_activeCamera].getConstantBuffer_CameraProperties(), PipelineStage::Stage_Fragment);
		state->setConstantBuffer(5, m_cbuffer_terrainMineralProperties, PipelineStage::Stage_Fragment);
	}

	// Terrain Mineral Spotlight with cookie State
	id = PipelineStateIdentifier::State_TerrainMineralSpotlightsWithCookie;
	state = &m_pipelineStates[id];
	{
		// Render View
		state->addRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_Summarise]);
		// Depth View
		state->setDepthStencilView(m_depthBufferDSV);
		// Viewport
		state->setViewport(m_viewport);
		// States
		state->m_blendStateResource.blendState = m_commonStates->Additive();
		state->m_rasterizerState = m_commonStates->CullCounterClockwise();
		state->m_depthState = m_DSS_DepthNoneAndStencilRead.Get();
		state->setStencilRef(2); // read only second bit
		// Shader
		state->setShader(m_shaderCollection[id]);
		// Sampler
		state->setSamplerState(0, m_commonStates->PointClamp(), PipelineStage::Stage_Fragment);
		// Topology
		state->setPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		// Shader Resource Views
		state->setShaderResourceView(0, m_deferredSRVs[DeferredResource::Deferred_WorldPosition], PipelineStage::Stage_Fragment);
		state->setShaderResourceView(1, m_deferredSRVs[DeferredResource::Deferred_WorldNormal], PipelineStage::Stage_Fragment);
		// Fragment Shader, slot 2: Spotlight cookie texture
		// ConstantBuffers
		state->setConstantBuffer(0, m_cbuffer_screenSize, PipelineStage::Stage_Fragment);
		state->setConstantBuffer(2, m_cbuffer_spotlightBatch, PipelineStage::Stage_Fragment);
		state->setConstantBuffer(3, m_cbuffer_volymetricLightSettings, PipelineStage::Stage_Fragment);
		state->setConstantBuffer(4, m_cameras[m_activeCamera].getConstantBuffer_CameraProperties(), PipelineStage::Stage_Fragment);
		state->setConstantBuffer(5, m_cbuffer_terrainMineralProperties, PipelineStage::Stage_Fragment);
	}
}

void Graphics::clearPipelineStates()
{
	// reset states
	for (size_t i = 0; i < PipelineStateIdentifier::NrOfStates; i++)
		m_pipelineStates[i] = PipelineState();
}

void Graphics::setActiveCameraIndex(size_t idx)
{
	if (m_activeCamera != idx)
	{
		m_activeCamera = (int)idx;
		m_updatePipelineStates = true; // switch to new camera
	}
}

size_t Graphics::getActiveCameraIndex() const
{
	return m_activeCamera;
}

void Graphics::pushPipelineInstance(std::shared_ptr<PipelineInstanceBase> instance, RenderingSection section)
{
	instance->m_draw = true;
	if (!instance->m_bound)
	{
		instance->m_bound = true;
		m_pipelineInstances[section].push_back(instance);
	}
}

void Graphics::pushPipelineInstance(std::shared_ptr<PipelineInstanceBase> instance, float distanceToCamera, RenderingSection section)
{
	// Overwrite sort factor
	instance->m_sortFactor = distanceToCamera;

	// push instance
	instance->m_draw = true;
	if (!instance->m_bound)
	{
		instance->m_bound = true;
		m_pipelineInstances[section].push_back(instance);
	}
}

void Graphics::pushLight(std::shared_ptr<DrawablePointLight> light)
{
	DirectX::BoundingFrustum bf = getActiveCamera().getBoundingFrustum();
	DirectX::BoundingSphere bs(light->m_data.m_position, light->m_data.m_radius);
	if (bf.Contains(bs)) // check if in frustum
	{
		light->m_draw = true;
		if (!light->m_bound)
		{
			light->m_bound = true;
			m_pointLights.push_back(light);
		}
	}
}

void Graphics::pushLight(std::shared_ptr<DrawableSpotlight> light)
{
	DirectX::BoundingFrustum bf = getActiveCamera().getBoundingFrustum();
	DirectX::BoundingFrustum bfLight(light->m_camera.getBoundingFrustum());
	if (bf.Contains(bfLight)) // check if in frustum
	{
		light->m_draw = true;
		if (!light->m_bound)
		{
			light->m_bound = true;
			m_spotlights.push_back(light);
		}
	}
}

bool Graphics::debugDraw_model(std::string fbxName, float3 position, DirectX::SimpleMath::Quaternion rotation, float3 scale, float3 color)
{
	Transformation transformation;
	transformation.setPosition(position);
	transformation.setRotation(rotation);
	transformation.setScale(scale);
	return debugDraw_model(fbxName, transformation.getMatrix(), color);
}

bool Graphics::debugDraw_model(std::string fbxName, const float4x4& worldMatrix, float3 color)
{
	// find
	int idx = -1;
	for (int i = 0; i < m_debugDrawModelBatches.size(); i++)
	{
		if (*m_debugDrawModelBatches[i] == fbxName)
		{
			idx = i;
			break;
		}
	}
	// create batch if wasnt found
	if (idx == -1)
	{
		std::shared_ptr<DebugDrawModelBatch> batch = std::make_shared<DebugDrawModelBatch>();
		if (!batch->load(fbxName))
			return false; // failed to find mesh
		m_debugDrawModelBatches.push_back(batch);
		idx = (int)m_debugDrawModelBatches.size() - 1;
	}
	// add instance
	std::shared_ptr<DebugDrawModelBatch>& batch = m_debugDrawModelBatches[idx];
	batch->add(worldMatrix, color);

	return true;
}

void Graphics::debugDraw_line(float3 startPosition, float3 endPosition, float3 color)
{
	m_debugDrawLineBatch.add(startPosition, endPosition, color);
}

void Graphics::debugDraw_boundingBox(const DirectX::BoundingBox& bb, float3 color)
{
	float3 corners[DirectX::BoundingBox::CORNER_COUNT];
	bb.GetCorners(corners);
	// front
	Graphics::getInstance()->debugDraw_line(corners[0], corners[1], color);
	Graphics::getInstance()->debugDraw_line(corners[1], corners[2], color);
	Graphics::getInstance()->debugDraw_line(corners[2], corners[3], color);
	Graphics::getInstance()->debugDraw_line(corners[3], corners[0], color);
	//back															
	Graphics::getInstance()->debugDraw_line(corners[4], corners[5], color);
	Graphics::getInstance()->debugDraw_line(corners[5], corners[6], color);
	Graphics::getInstance()->debugDraw_line(corners[6], corners[7], color);
	Graphics::getInstance()->debugDraw_line(corners[7], corners[4], color);
	//edges															
	Graphics::getInstance()->debugDraw_line(corners[0], corners[4], color);
	Graphics::getInstance()->debugDraw_line(corners[1], corners[5], color);
	Graphics::getInstance()->debugDraw_line(corners[2], corners[6], color);
	Graphics::getInstance()->debugDraw_line(corners[3], corners[7], color);
}

void Graphics::debugDraw_boundingOrientedBox(const DirectX::BoundingOrientedBox& bb, float3 color)
{
	float3 corners[DirectX::BoundingOrientedBox::CORNER_COUNT];
	bb.GetCorners(corners);
	// front
	Graphics::getInstance()->debugDraw_line(corners[0], corners[1], color);
	Graphics::getInstance()->debugDraw_line(corners[1], corners[2], color);
	Graphics::getInstance()->debugDraw_line(corners[2], corners[3], color);
	Graphics::getInstance()->debugDraw_line(corners[3], corners[0], color);
	//back															
	Graphics::getInstance()->debugDraw_line(corners[4], corners[5], color);
	Graphics::getInstance()->debugDraw_line(corners[5], corners[6], color);
	Graphics::getInstance()->debugDraw_line(corners[6], corners[7], color);
	Graphics::getInstance()->debugDraw_line(corners[7], corners[4], color);
	//edges															
	Graphics::getInstance()->debugDraw_line(corners[0], corners[4], color);
	Graphics::getInstance()->debugDraw_line(corners[1], corners[5], color);
	Graphics::getInstance()->debugDraw_line(corners[2], corners[6], color);
	Graphics::getInstance()->debugDraw_line(corners[3], corners[7], color);
}

void Graphics::debugDraw_frustum(const DirectX::BoundingFrustum& bf, float3 color)
{
	float3 corners[DirectX::BoundingFrustum::CORNER_COUNT];
	bf.GetCorners(corners);
	// spheres
	for (size_t i = 0; i < DirectX::BoundingFrustum::CORNER_COUNT; i++)
		Graphics::getInstance()->debugDraw_model("sphere.fbx", corners[i], DirectX::SimpleMath::Quaternion(), float3(0.1f), color);
	// front
	Graphics::getInstance()->debugDraw_line(corners[0], corners[1], color);
	Graphics::getInstance()->debugDraw_line(corners[1], corners[2], color);
	Graphics::getInstance()->debugDraw_line(corners[2], corners[3], color);
	Graphics::getInstance()->debugDraw_line(corners[3], corners[0], color);
	//back															
	Graphics::getInstance()->debugDraw_line(corners[4], corners[5], color);
	Graphics::getInstance()->debugDraw_line(corners[5], corners[6], color);
	Graphics::getInstance()->debugDraw_line(corners[6], corners[7], color);
	Graphics::getInstance()->debugDraw_line(corners[7], corners[4], color);
	//edges															
	Graphics::getInstance()->debugDraw_line(corners[0], corners[4], color);
	Graphics::getInstance()->debugDraw_line(corners[1], corners[5], color);
	Graphics::getInstance()->debugDraw_line(corners[2], corners[6], color);
	Graphics::getInstance()->debugDraw_line(corners[3], corners[7], color);
}

void Graphics::drawPipelineStates()
{
	m_cbuffer_scannerProperties.updateBuffer(); // TODO ugly! Find a place to move it.

	// Update Debug List
	Profiler::start("DebugDrawList (Models)");
	pushDebugModelListToCallStack();
	Profiler::stop();
	Profiler::start("DebugDrawList (Lines)");
	m_debugDrawLineBatch.draw();
	Profiler::stop();
	m_debugDrawSRVs.draw();

	// Remove instances not set to be drawn
	Profiler::start("Remove Instances");
	for (size_t i = 0; i < RenderingSection::NrOfRenderingSections; i++)
		filterRenderable(m_pipelineInstances[i]);
	filterRenderable(m_pointLights);
	filterRenderable(m_spotlights);
	filterRenderable(m_shadowRendering_octreeList);
	Profiler::stop();

	// Handle shadow octrees
	Profiler::start("Cull Shadow Instances");
	setupShadowRendering();
	Profiler::stop();

	// Sort instances
	Profiler::start("Draw Sort");
	for (size_t i = 0; i < RenderingSection::NrOfRenderingSections; i++)
		sortPipelineInstances(m_pipelineInstances[i]);
	Profiler::stop();

	// Shadow Rendering
	GPUProfiler::start("Shadow Rendering");
	Profiler::start("Shadow Rendering");
	drawShadows();
	Profiler::stop();
	GPUProfiler::stop("Shadow Rendering");

	// Create light resources
	setupLightRendering();

	/* --- FIRST DEFERRED STEP --- */
	Profiler::start("Deferred 1st Step");
	// Bind and Call (Opaque)
	GPUProfiler::start("Opaque Rendering");
	drawPipelineInstances(m_pipelineInstances[RenderingSection::OpaqueRendering]); // Opaque
	GPUProfiler::stop("Opaque Rendering");

	// copy depth to small depth texture
	GPUProfiler::start("SmallDepth");
	drawDeferredSmallDepth();
	GPUProfiler::stop("SmallDepth");

	// Bind and Call (Post First Deferred Step)
	Profiler::start("Draw Post First Deferred");
	drawPipelineInstances(m_pipelineInstances[RenderingSection::PostFirstDeferredRendering]);
	Profiler::stop();

	// Bind and Call (Viewspace opaque)
	GPUProfiler::start("Viewspace Rendering");
	drawPipelineInstances(m_pipelineInstances[RenderingSection::ViewspaceRendering]); // Opaque
	GPUProfiler::stop("Viewspace Rendering");

	Profiler::stop(); // Deferred 1st step

	/* --- SSAO STEP --- */
	GPUProfiler::start("SSAO");
	Profiler::start("SSAO step");
	drawDeferredSSAO();
	Profiler::stop();
	GPUProfiler::stop("SSAO");

	// Editor background
	GPUProfiler::start("EditorBackground");
	drawEditorBackground();
	GPUProfiler::stop("EditorBackground");

	GPUProfiler::start("Reflections");
	Profiler::start("Draw Reflections");
	drawDeferredReflections();
	Profiler::stop();
	GPUProfiler::stop("Reflections");

	/* --- SECONDS DEFERRED STEP --- */
	Profiler::start("Deferred 2nd Step");
	drawDeferredStepTwo();
	Profiler::stop();

	// Terrain Mineral
	GPUProfiler::start("Terrain Mineral");
	Profiler::start("Terrain Mineral");
	drawTerrainMineral();
	Profiler::stop();
	GPUProfiler::stop("Terrain Mineral");

	// Refraction
	GPUProfiler::start("Refraction");
	Profiler::start("Refraction step");
	drawDeferredRefraction();
	Profiler::stop();
	GPUProfiler::stop("Refraction");

	// Bind and Call (Post Deferred)
	Profiler::start("Draw Post");
	drawPipelineInstances(m_pipelineInstances[RenderingSection::PostDeferredRendering]);
	Profiler::stop();

	// Editor Grid
	GPUProfiler::start("EditorGrid");
	drawEditorGrid();
	GPUProfiler::stop("EditorGrid");

	// Volumetric Fog
	GPUProfiler::start("Volumetric Fog");
	Profiler::start("Volymetric Fog");
	drawDeferredVolumetricFog();
	Profiler::stop();
	GPUProfiler::stop("Volumetric Fog");

	// Bloom
	GPUProfiler::start("Bloom");
	Profiler::start("Bloom");
	if (m_bloomEnabled)
		drawDeferredBloom();
	Profiler::stop();
	GPUProfiler::stop("Bloom");

	// Glow
	GPUProfiler::start("Glow");
	if (m_enableGlow)
		drawDeferredGlow();
	GPUProfiler::stop("Glow");

	// Bind and Call (Late)
	Profiler::start("Draw late");
	drawPipelineInstances(m_pipelineInstances[RenderingSection::LateRendering]);
	Profiler::stop();

	// Outline rendering
	filterRenderable(m_outlineRequests);
	GPUProfiler::start("Outlines");
	Profiler::start("Outlines");
	drawOutlines();
	Profiler::stop();
	GPUProfiler::stop("Outlines");

	/* --- POST PROCESSING --- */

	GPUProfiler::start("FXAA");
	if (m_enableFXAA)
		drawDeferredFXAA();
	else
		drawViewOnRenderTarget(m_deferredSRVs[DeferredResource::Deferred_Summarise], m_deferredRTVs[DeferredResource::Deferred_Summarise_FXAA]);
	GPUProfiler::stop("FXAA");

	if (m_renderingOverview != -1) {
		drawViewOnRenderTarget(m_deferredSRVs[m_renderingOverview], m_deferredRTVs[DeferredResource::Deferred_Summarise_FXAA]); // overwrite texture
	}

	GPUProfiler::start("Gamma Correction");
	if (m_enableGammaCorrection)
		drawDeferredGammaCorrection();
	else
		drawViewOnRenderTarget(m_deferredSRVs[DeferredResource::Deferred_Summarise_FXAA], m_deferredRTVs[DeferredResource::Deferred_Summarise_Gamma]);
	GPUProfiler::stop("Gamma Correction");

	// final step
	drawViewOnRenderTarget(m_deferredSRVs[DeferredResource::Deferred_Summarise_Gamma], m_backbufferRTV); // Render to screen
}

void Graphics::createResources()
{
	// Shaders
	D3D11_INPUT_ELEMENT_DESC inputLayout_pasteSRV[] = {
		{ "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0 }
	};
	m_shader_pasteSRV.createShaders(
		"VertexShader_quad.hlsl", "", "PixelShader_pasteSRV.hlsl", inputLayout_pasteSRV,
		2);
	m_shader_pasteColor.createShaders(
		"VertexShader_quad.hlsl", "", "PixelShader_pasteColor.hlsl", inputLayout_pasteSRV,
		2);
	m_shader_deferredReflections.createShaders(
		"VertexShader_quad.hlsl", "", "PixelShader_deferred_reflections.hlsl", inputLayout_pasteSRV,
		2);
	m_shader_deferredAmbient.createShaders(
		"VertexShader_quad.hlsl", "", "PixelShader_deferred_ambient.hlsl", inputLayout_pasteSRV,
		2);
	m_shader_deferredPointLight.createShaders(
		"VertexShader_quad.hlsl", "", "PixelShader_deferred_pointLight.hlsl", inputLayout_pasteSRV,
		2);
	m_shader_deferredPointLight_volumetric.createShaders(
		"VertexShader_quad.hlsl", "", "PixelShader_deferred_pointLight_volumetric.hlsl", inputLayout_pasteSRV,
		2);
	m_shader_deferred_volumetricBlurring.createShaders(
		"VertexShader_quad.hlsl", "", "PixelShader_deferred_volumetricBlurring.hlsl", inputLayout_pasteSRV,
		2);
	m_shader_deferred_volumetricDepth.createShaders(
		"VertexShader_quad.hlsl", "", "PixelShader_deferred_volumetricDepth.hlsl", inputLayout_pasteSRV,
		2);
	m_shader_deferredSpotlight.createShaders(
		"VertexShader_quad.hlsl", "", "PixelShader_deferred_spotlight.hlsl", inputLayout_pasteSRV,
		2);
	m_shader_deferredSpotlight_shadowMap.createShaders(
		"VertexShader_quad.hlsl", "", "PixelShader_deferred_spotlight_shadowMap.hlsl", inputLayout_pasteSRV,
		2);
	m_shader_deferredCookieSpotlight.createShaders(
		"VertexShader_quad.hlsl", "", "PixelShader_deferred_spotlightWithCookie.hlsl", inputLayout_pasteSRV,
		2);
	m_shader_deferredCookieSpotlight_shadowMap.createShaders(
		"VertexShader_quad.hlsl", "", "PixelShader_deferred_spotlightWithCookie_shadowMap.hlsl", inputLayout_pasteSRV,
		2);
	m_shader_deferredSpotlight_volymetricLight.createShaders(
		"VertexShader_quad.hlsl", "", "PixelShader_deferred_spotlight_volymetricLight.hlsl", inputLayout_pasteSRV,
		2);
	m_shader_deferredSpotlight_volymetricLight_shadowMap.createShaders(
		"VertexShader_quad.hlsl", "", "PixelShader_deferred_spotlight_volymetricLight_shadowMap.hlsl", inputLayout_pasteSRV,
		2);
	m_shader_FXAA.createShaders(
		"VertexShader_quad.hlsl", "", "PixelShader_FXAA.hlsl", inputLayout_pasteSRV,
		2);
	m_shader_gammaCorrection.createShaders(
		"VertexShader_quad.hlsl", "", "PixelShader_gammaCorrection.hlsl", inputLayout_pasteSRV,
		2);

	m_shader_glowHorizontal.createShaders(
		"VertexShader_quad.hlsl", "", "PixelShader_glowHorizontal.hlsl", inputLayout_pasteSRV,
		2);
	m_shader_glowVertical.createShaders(
		"VertexShader_quad.hlsl", "", "PixelShader_glowVertical.hlsl", inputLayout_pasteSRV,
		2);

	D3D11_INPUT_ELEMENT_DESC inputLayout_MarchingCubes[] = {
		{"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT , D3D11_INPUT_PER_VERTEX_DATA, 0 }
	};
	m_shader_shadow.createShaders(
		"VertexShader_shadow.hlsl", "", "", inputLayout_MarchingCubes,
		2);


	// Quad Vertex Buffer
	m_vbuffer_quad.resize(6);
	m_vbuffer_quad[0] = float4(1, 1, 1, 0);
	m_vbuffer_quad[1] = float4(1, -1, 1, 1);
	m_vbuffer_quad[2] = float4(-1, 1, 0, 0);
	m_vbuffer_quad[3] = float4(-1, -1, 0, 1);
	m_vbuffer_quad[4] = float4(-1, 1, 0, 0);
	m_vbuffer_quad[5] = float4(1, -1, 1, 1);
	m_vbuffer_quad.updateBuffer();

	// Constant Buffer (Screen Size)
	m_cbuffer_screenSize.x = (float)getClientSize().x;
	m_cbuffer_screenSize.y = (float)getClientSize().y;
	m_cbuffer_screenSize.updateBuffer();
	m_cbuffer_targetSize.init();
	// Cbuffer color
	m_cbuffer_color.init();
	// light
	m_cbuffer_lightBatch.updateBuffer();
	// ambient
	float4 ambient = float4(1, 1, 1, 0.02f);
	m_cbuffer_ambient.set(ambient);
	m_cbuffer_ambient.init();
	// gamma
	m_cbuffer_gamma.set(float4(m_gamma, 0, 0, 0));
	m_cbuffer_gamma.init();
	// SSAO
	m_ssao.init();
	// Glow
	m_cbuffer_glowIntensity.init();
	// Volymetric Light
	m_cbuffer_volymetricLightSettings.init();
	// Scanning Effect Properties Buffer
	m_cbuffer_scannerProperties.init();
	// Terrain Mineral
	m_cbuffer_terrainMineralProperties.init();
	// setup camera
	for (size_t i = 0; i < CAMERA_COUNT; i++)
	{
		m_cameras[i].setProjection(DirectX::XM_PI / 2.5f, getClientSize().x / (float)getClientSize().y, 0.001f, 100);
		m_cameras[i].init(); // create buffers
	}

	m_debugDrawSRVs.init();

	float2 lightRectSize = float2(1.f / m_lightRectWidth, 1.f / m_lightRectHeight);
	m_lightRectPasses.resize(m_lightRectWidth);
	for (size_t x = 0; x < m_lightRectPasses.size(); x++)
	{
		m_lightRectPasses[x].resize(m_lightRectHeight);
		for (size_t y = 0; y < m_lightRectPasses[x].size(); y++)
		{
			m_lightRectPasses[x][y] = float4(
				x * lightRectSize.x,
				y * lightRectSize.y,
				(x + 1) * lightRectSize.x,
				(y + 1) * lightRectSize.y);
		}
	}
}

void Graphics::createBloomResources(IDXGISwapChain1* swapChain)
{
	DXGI_SWAP_CHAIN_DESC1 scd;
	swapChain->GetDesc1(&scd);
	for (size_t i = 0; i < 2; i++)
	{
		Microsoft::WRL::ComPtr<ID3D11Texture2D> tex2D;
		CreateTexture2D(tex2D, DirectX::XMINT2(scd.Width / 2, scd.Height / 2),
			DXGI_FORMAT_R16G16B16A16_FLOAT,
			D3D11_USAGE_DEFAULT,
			D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE);
		CreateShaderResourceView(m_bloomSRV[i], tex2D);
		CreateRenderTargetView(m_bloomRTV[i], tex2D);
	}
}

void Graphics::drawDeferredStepTwo()
{
	// Ambient
	GPUProfiler::start("Ambient");
	drawDeferredAmbient();
	GPUProfiler::stop("Ambient");
	// Light Heatmap (debug)
	if (m_drawLightHeatmap)
		drawDeferredPointLightHeatmap();
	if (m_drawSpotlightHeatmap)
		drawDeferredSpotlightHeatmap();
	// Lights
	GPUProfiler::start("PointLights");
	Profiler::start("PointLights");
	drawDeferredPointLights();
	Profiler::stop();
	GPUProfiler::stop("PointLights");
	GPUProfiler::start("Spotlights");
	Profiler::start("Spotlights");
	drawDeferredSpotlights();
	Profiler::stop();
	GPUProfiler::stop("Spotlights");
}

void Graphics::drawEditorBackground()
{
	if (!m_renderEditorBackgroundAndGrid)
		return;

	// Bind BackBuffer, DepthBuffer and viewport
	Graphics3D::OMSetRenderTargets(1, m_deferredRTVs[DeferredResource::Deferred_Summarise].GetAddressOf(), NULL);
	Graphics3D::RSSetViewports(1, &m_viewport);

	// Bind States
	float blendFactor[4] = { 0 };
	Graphics3D::OMSetBlendState(m_commonStates->Opaque(), blendFactor, 0xffffffff);
	Graphics3D::OMSetDepthStencilState(m_DSS_DepthNoneAndStencilRead.Get(), 1);
	Graphics3D::RSSetState(m_commonStates->CullCounterClockwise());

	// Bind Shader
	m_shaderCollection[PipelineStateIdentifier::State_EditorBackground].bindShadersAndLayout();

	// Bind Deferred Views
	// ...

	// Bind Vertex Data
	m_vbuffer_quad.bind(0);
	Graphics3D::IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// Bind Constant Buffers
	m_cbuffer_screenCoords.set(float4(0, 0, 1, 1));
	m_cbuffer_screenCoords.updateBuffer();
	m_cbuffer_screenCoords.bindVS(0);
	EditorBackgroundCBuffer data;
	float3 points[DirectX::BoundingBox::CORNER_COUNT];
	DirectX::BoundingFrustum frustum = getActiveCamera().getBoundingFrustum();
	frustum.GetCorners(points);
	data.origin = float4(frustum.Origin.x, frustum.Origin.y, frustum.Origin.z, 1.f);
	for (size_t i = 0; i < 4; i++)
		data.corners[i] = float4(points[i].x, points[i].y, points[i].z, 1.f);
	m_editorBackgroundCBuffer.set(data);
	m_editorBackgroundCBuffer.updateBuffer();
	m_editorBackgroundCBuffer.bindPS(1);
	// Set Sampler
	ID3D11SamplerState* samplers[] = { m_commonStates->AnisotropicWrap() };
	Graphics3D::PSSetSamplers(0, 1, samplers);

	// Draw
	Graphics3D::Draw(6, 0);
}

void Graphics::drawEditorGrid()
{
	if (!m_renderEditorBackgroundAndGrid)
		return;

	// Bind BackBuffer, DepthBuffer and viewport
	Graphics3D::OMSetRenderTargets(1, m_deferredRTVs[DeferredResource::Deferred_Summarise].GetAddressOf(), NULL);
	Graphics3D::RSSetViewports(1, &m_viewport);

	// Bind States
	float blendFactor[4] = { 0 };
	Graphics3D::OMSetBlendState(m_commonStates->NonPremultiplied(), blendFactor, 0xffffffff);
	Graphics3D::OMSetDepthStencilState(m_DSS_DepthNoneAndStencilRead.Get(), 1);
	Graphics3D::RSSetState(m_commonStates->CullCounterClockwise());

	// Bind Shader
	m_shaderCollection[PipelineStateIdentifier::State_EditorGrid].bindShadersAndLayout();

	// Bind Deferred Views
	Graphics3D::PSSetShaderResources(0, 1, m_deferredSRVs[Deferred_ViewPosition].GetAddressOf());

	// Bind Vertex Data
	m_vbuffer_quad.bind(0);
	Graphics3D::IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// Bind Constant Buffers
	m_cbuffer_screenCoords.set(float4(0, 0, 1, 1));
	m_cbuffer_screenCoords.updateBuffer();
	m_cbuffer_screenCoords.bindVS(0);
	m_cbuffer_screenSize.updateBuffer();
	m_cbuffer_screenSize.bindPS(0);
	EditorBackgroundCBuffer data;
	float3 points[DirectX::BoundingBox::CORNER_COUNT];
	DirectX::BoundingFrustum frustum = getActiveCamera().getBoundingFrustum();
	frustum.GetCorners(points);
	data.origin = float4(frustum.Origin.x, frustum.Origin.y, frustum.Origin.z, 1.f);
	for (size_t i = 0; i < 4; i++)
		data.corners[i] = float4(points[i].x, points[i].y, points[i].z, 1.f);
	m_editorBackgroundCBuffer.set(data);
	m_editorBackgroundCBuffer.updateBuffer();
	m_editorBackgroundCBuffer.bindPS(1);
	// Set Sampler
	ID3D11SamplerState* samplers[] = { m_commonStates->AnisotropicWrap() };
	Graphics3D::PSSetSamplers(0, 1, samplers);

	// Draw
	Graphics3D::Draw(6, 0);
}

void Graphics::drawDeferredSSAO()
{
	m_ssao.updateBuffers(); // update ssao settings with imgui

	if (!m_ssao.isEnabled())
	{
		float white[] = { 1, 1, 1, 1 };
		Graphics3D::ClearRenderTargetView(m_deferredRTVs[DeferredResource::Deferred_AmbientOcclusionBlurred].Get(), white);
		return;
	}
	// Bind BackBuffer, DepthBuffer and viewport
	Graphics3D::OMSetRenderTargets(1, m_deferredRTVs[DeferredResource::Deferred_AmbientOcclusion].GetAddressOf(), NULL);
	Graphics3D::RSSetViewports(1, &m_viewport);

	// Bind States
	float blendFactor[4] = { 0 };
	Graphics3D::OMSetBlendState(m_commonStates->Opaque(), blendFactor, 0xffffffff);
	Graphics3D::OMSetDepthStencilState(m_DSS_DepthNoneAndStencilRead.Get(), 1);
	Graphics3D::RSSetState(m_commonStates->CullCounterClockwise());

	// Bind Shader
	m_shaderCollection[PipelineStateIdentifier::State_SSAO].bindShadersAndLayout();

	// Bind Deferred Views
	ID3D11ShaderResourceView* srvs[4] = { nullptr };
	srvs[0] = m_deferredSRVs[Deferred_Normal].Get();
	srvs[1] = m_deferredSRVs[Deferred_ViewPosition].Get();
	srvs[2] = m_depthBufferSRV.Get();
	srvs[3] = m_deferredSRVs[Deferred_SmallDepth].Get();
	Graphics3D::PSSetShaderResources(0, 4, srvs);

	// Bind other shader resource views
	ID3D11ShaderResourceView* srvs_ssao[1] = { m_ssao.getTexture() };
	Graphics3D::PSSetShaderResources(6, 1, srvs_ssao);

	// Bind Vertex Data
	m_vbuffer_quad.bind(0);
	Graphics3D::IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// Bind Constant Buffers
	m_cbuffer_screenCoords.set(float4(0, 0, 1, 1));
	m_cbuffer_screenCoords.updateBuffer();
	m_cbuffer_screenCoords.bindVS(0);
	m_ssao.bind(3);

	Graphics3D::PSSetConstantBuffers(2, 1, getActiveCamera().getConstantBuffer_CameraMatrices().GetAddressOf());
	Graphics3D::PSSetConstantBuffers(4, 1, getActiveCamera().getConstantBuffer_CameraProjectionProperties().GetAddressOf());

	// Set Sampler
	ID3D11SamplerState* samplers[] = { m_commonStates->PointClamp() };
	Graphics3D::PSSetSamplers(0, 1, samplers);

	// Draw
	Graphics3D::Draw(6, 0);

	// blur image	
	// setup variables
	lockDC();
	m_bpostProcess->SetEffect(DirectX::BasicPostProcess::GaussianBlur_5x5);
	m_bpostProcess->SetGaussianParameter(1.f);
	unlockDC();

	// blur three times to remove artifacts
	lockDC();
	m_bpostProcess->SetSourceTexture(m_deferredSRVs[DeferredResource::Deferred_AmbientOcclusion].Get());
	unlockDC();
	Graphics3D::OMSetRenderTargets(1, m_deferredRTVs[DeferredResource::Deferred_AmbientOcclusionBlurred].GetAddressOf(), NULL);
	lockDC();
	m_bpostProcess->Process(m_deviceContext.Get());
	unlockDC();

	lockDC();
	m_bpostProcess->SetSourceTexture(m_deferredSRVs[DeferredResource::Deferred_AmbientOcclusionBlurred].Get());
	unlockDC();
	Graphics3D::OMSetRenderTargets(1, m_deferredRTVs[DeferredResource::Deferred_AmbientOcclusion].GetAddressOf(), NULL);
	lockDC();
	m_bpostProcess->Process(m_deviceContext.Get());
	unlockDC();

	lockDC();
	m_bpostProcess->SetSourceTexture(m_deferredSRVs[DeferredResource::Deferred_AmbientOcclusion].Get());
	unlockDC();
	Graphics3D::OMSetRenderTargets(1, m_deferredRTVs[DeferredResource::Deferred_AmbientOcclusionBlurred].GetAddressOf(), NULL);
	lockDC();
	m_bpostProcess->Process(m_deviceContext.Get());
	unlockDC();
}

void Graphics::drawDeferredFXAA()
{
	// Bind BackBuffer, DepthBuffer and viewport
	Graphics3D::OMSetRenderTargets(1, m_deferredRTVs[DeferredResource::Deferred_Summarise_FXAA].GetAddressOf(), nullptr);
	Graphics3D::RSSetViewports(1, &m_viewport);

	// Bind States
	float blendFactor[4] = { 0 };
	Graphics3D::OMSetBlendState(m_commonStates->Opaque(), blendFactor, 0xffffffff);
	Graphics3D::OMSetDepthStencilState(m_commonStates->DepthNone(), 1);
	Graphics3D::RSSetState(m_commonStates->CullCounterClockwise());

	// Bind Shader
	m_shader_FXAA.bindShadersAndLayout();

	// Bind Deferred Views
	Graphics3D::PSSetShaderResources(0, 1, m_deferredSRVs[DeferredResource::Deferred_Summarise].GetAddressOf());

	// Bind Vertex Data
	m_vbuffer_quad.bind(0);
	Graphics3D::IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// Bind Constant Buffers
	m_cbuffer_screenCoords.set(float4(0, 0, 1, 1));
	m_cbuffer_screenCoords.updateBuffer();
	m_cbuffer_screenCoords.bindVS(0);
	m_cbuffer_screenSize.bindPS(0);

	// Set Sampler
	ID3D11SamplerState* samplers[] = { m_commonStates->AnisotropicClamp() };
	Graphics3D::PSSetSamplers(0, 1, samplers);

	// Draw
	Graphics3D::Draw(6, 0);
}

void Graphics::drawDeferredReflections()
{
	// Bind BackBuffer, DepthBuffer and viewport
	Graphics3D::OMSetRenderTargets(1, m_deferredRTVs[DeferredResource::Deferred_Reflections].GetAddressOf(), m_depthBufferDSV.Get());
	D3D11_TEXTURE2D_DESC tex2D_desc = Graphics3D::getTexture2DDescription(m_deferredRTVs[DeferredResource::Deferred_Reflections]);
	D3D11_VIEWPORT viewport = m_viewport;
	viewport.Width = (FLOAT)tex2D_desc.Width;
	viewport.Height = (FLOAT)tex2D_desc.Height;
	Graphics3D::RSSetViewports(1, &viewport);

	// Bind States
	float blendFactor[4] = { 0 };
	Graphics3D::OMSetBlendState(m_commonStates->Opaque(), blendFactor, 0xffffffff);
	Graphics3D::OMSetDepthStencilState(m_DSS_DepthNoneAndStencilRead.Get(), 1);
	Graphics3D::RSSetState(m_commonStates->CullCounterClockwise());

	// Bind Shader
	m_shader_deferredReflections.bindShadersAndLayout();

	// Bind Deferred Views
	Graphics3D::PSSetShaderResources(0, 1, m_deferredSRVs[DeferredResource::Deferred_Roughness].GetAddressOf());
	Graphics3D::PSSetShaderResources(1, 1, m_deferredSRVs[DeferredResource::Deferred_Metallicness].GetAddressOf());
	Graphics3D::PSSetShaderResources(2, 1, m_deferredSRVs[DeferredResource::Deferred_Normal].GetAddressOf());
	Graphics3D::PSSetShaderResources(3, 1, m_deferredSRVs[DeferredResource::Deferred_ViewPosition].GetAddressOf());
	Graphics3D::PSSetShaderResources(4, 1, m_deferredSRVs[DeferredResource::Deferred_Summarise].GetAddressOf());

	// Bind Vertex Data
	m_vbuffer_quad.bind(0);
	Graphics3D::IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// Bind Constant Buffers
	m_cbuffer_screenCoords.set(float4(0, 0, 1, 1));
	m_cbuffer_screenCoords.updateBuffer();
	m_cbuffer_screenCoords.bindVS(0);
	m_cbuffer_screenSize.bindPS(0);
	Graphics3D::PSSetConstantBuffers(1, 1, m_cameras[m_activeCamera].getConstantBuffer_CameraMatrices().GetAddressOf());
	Graphics3D::PSSetConstantBuffers(2, 1, m_cameras[m_activeCamera].getConstantBuffer_CameraProjectionProperties().GetAddressOf());
	m_cbuffer_volymetricLightSettings.bindPS(3);

	// Set Sampler
	ID3D11SamplerState* samplers[] = { m_commonStates->PointClamp() };
	Graphics3D::PSSetSamplers(0, 1, samplers);

	// Draw
	Graphics3D::Draw(6, 0);
}

void Graphics::drawTerrainMineral()
{
	GPUProfiler::start("Terrain Mineral Ambient");
	drawTerrainMineralAmbient();
	GPUProfiler::stop("Terrain Mineral Ambient");
	GPUProfiler::start("Terrain Mineral PointLights");
	drawTerrainMineralPointLights();
	GPUProfiler::stop("Terrain Mineral PointLights");
	GPUProfiler::start("Terrain Mineral Spotlights");
	drawTerrainMineralSpotlights();
	GPUProfiler::stop("Terrain Mineral Spotlights");
	GPUProfiler::start("Terrain Mineral Spotlights w cookies");
	drawTerrainMineralSpotlightsWithCookie();
	GPUProfiler::stop("Terrain Mineral Spotlights w cookies");
}

void Graphics::drawTerrainMineralAmbient()
{
	m_pipelineStates[PipelineStateIdentifier::State_TerrainMineralAmbient].bind();

	m_cbuffer_screenCoords.set(float4(0, 0, 1, 1));
	m_cbuffer_screenCoords.updateBuffer();

	PipelineInstance pipeInstance(PipelineStateIdentifier::State_TerrainMineralAmbient);
	pipeInstance.setConstantBuffer(0, m_cbuffer_screenCoords, PipelineStage::Stage_Vertex);
	pipeInstance.setVertexBuffer(0, m_vbuffer_quad);
	pipeInstance.setVertexDrawCall(6, 0);
	pipeInstance.bind();
	pipeInstance.call();
}

void Graphics::drawTerrainMineralPointLights()
{
	m_pipelineStates[PipelineStateIdentifier::State_TerrainMineralPointLights].bind();

	m_cbuffer_screenCoords.set(float4(0, 0, 1, 1));
	m_cbuffer_screenCoords.updateBuffer();

	PipelineInstance pipeInstance(PipelineStateIdentifier::State_TerrainMineralPointLights);
	pipeInstance.setConstantBuffer(0, m_cbuffer_screenCoords, PipelineStage::Stage_Vertex);
	pipeInstance.setVertexBuffer(0, m_vbuffer_quad);
	pipeInstance.setVertexDrawCall(6, 0);
	pipeInstance.bind();

	// Draw light passes
	Profiler::start("LightPasses");
	for (size_t x = 0; x < m_lightRectPasses.size(); x++)
	{
		for (size_t y = 0; y < m_lightRectPasses[x].size(); y++)
		{
			float4 uvRect = m_lightRectPasses[x][y];
			m_cbuffer_screenCoords.set(uvRect);
			m_cbuffer_screenCoords.updateBuffer();

			m_cbuffer_lightBatch.m_lightCount = 0; // reset lightBatch

			for (size_t i = 0; i < m_pointlights_screenRect.size(); i++)
			{
				float4 lightUVRect = m_pointlights_screenRect[i];
				// check intersection
				if (lightUVRect.x < uvRect.z && lightUVRect.y < uvRect.w && lightUVRect.z > uvRect.x && lightUVRect.w > uvRect.y)
				{
					// draw light
					PointLightBufferData data = m_pointLights[i]->m_data;
					m_cbuffer_lightBatch.m_lights[m_cbuffer_lightBatch.m_lightCount] = data;
					m_cbuffer_lightBatch.m_lightCount++;
				}
				// if batch is full or if last light
				if (m_cbuffer_lightBatch.m_lightCount == LIGHTBATCH_COUNT || i == m_pointLights.size() - 1)
				{
					// update lightbatch buffer
					m_cbuffer_lightBatch.updateBuffer();
					// Draw Call
					pipeInstance.call();

					// reset light batch
					m_cbuffer_lightBatch.m_lightCount = 0;
				}
			}
		}
	}
	Profiler::stop();
}

void Graphics::drawTerrainMineralSpotlights()
{
	m_pipelineStates[PipelineStateIdentifier::State_TerrainMineralSpotlights].bind();

	m_cbuffer_screenCoords.set(float4(0, 0, 1, 1));
	m_cbuffer_screenCoords.updateBuffer();

	PipelineInstance pipeInstance(PipelineStateIdentifier::State_TerrainMineralSpotlights);
	pipeInstance.setConstantBuffer(0, m_cbuffer_screenCoords, PipelineStage::Stage_Vertex);
	pipeInstance.setVertexBuffer(0, m_vbuffer_quad);
	pipeInstance.setVertexDrawCall(6, 0);
	pipeInstance.bind();

	// Draw spotlights
	for (size_t x = 0; x < m_lightRectPasses.size(); x++)
	{
		for (size_t y = 0; y < m_lightRectPasses[x].size(); y++)
		{
			float4 uvRect = m_lightRectPasses[x][y];
			m_cbuffer_screenCoords.set(uvRect);
			m_cbuffer_screenCoords.updateBuffer();

			m_cbuffer_spotlightBatch.m_lightCount = 0;
			for (size_t iLight = 0; iLight < m_spotlights.size(); iLight++)
			{
				float4 lightUVRect = m_spotlights_screenRect[iLight];
				bool insideChunk = (lightUVRect.x < uvRect.z&& lightUVRect.y < uvRect.w&& lightUVRect.z > uvRect.x&& lightUVRect.w > uvRect.y);
				bool correctTexture = (m_spotlights[iLight]->m_srv_lightCookie.Get() == nullptr);
				if (insideChunk && correctTexture)
				{
					// Transform to view space
					SpotlightBufferData data = m_spotlights[iLight]->m_data;

					// Set buffers
					m_cbuffer_spotlightBatch.m_lights[m_cbuffer_spotlightBatch.m_lightCount] = data;
					m_cbuffer_spotlightBatch.m_lightCount++;
				}
				// draw if batch is full or if last light
				bool isBufferFull = (m_cbuffer_spotlightBatch.m_lightCount == LIGHTBATCH_COUNT);
				bool isLastLightAndBufferNotEmpty = (m_cbuffer_spotlightBatch.m_lightCount > 0 && iLight == m_spotlights.size() - 1);
				if (isBufferFull || isLastLightAndBufferNotEmpty)
				{
					// update lightbatch buffer
					m_cbuffer_spotlightBatch.updateBuffer();
					// Draw
					Graphics3D::Draw(6, 0);

					// reset light batch
					m_cbuffer_spotlightBatch.m_lightCount = 0;
				}
			}
		}
	}
}

void Graphics::drawTerrainMineralSpotlightsWithCookie()
{
	m_pipelineStates[PipelineStateIdentifier::State_TerrainMineralSpotlightsWithCookie].bind();

	m_cbuffer_screenCoords.set(float4(0, 0, 1, 1));
	m_cbuffer_screenCoords.updateBuffer();

	PipelineInstance pipeInstance(PipelineStateIdentifier::State_TerrainMineralSpotlightsWithCookie);
	pipeInstance.setConstantBuffer(0, m_cbuffer_screenCoords, PipelineStage::Stage_Vertex);
	pipeInstance.setVertexBuffer(0, m_vbuffer_quad);
	pipeInstance.setVertexDrawCall(6, 0);
	pipeInstance.bind();

	// Draw spotlights with cookies
	for (size_t x = 0; x < m_lightRectPasses.size(); x++)
	{
		for (size_t y = 0; y < m_lightRectPasses[x].size(); y++)
		{
			float4 uvRect = m_lightRectPasses[x][y];
			m_cbuffer_screenCoords.set(uvRect);
			m_cbuffer_screenCoords.updateBuffer();

			for (size_t iTexture = 0; iTexture < m_spotlight_cookieCollection.size(); iTexture++)
			{
				// bind texture
				Graphics3D::PSSetShaderResources(2, 1, m_spotlight_cookieCollection[iTexture].GetAddressOf());
				// draw batch
				m_cbuffer_spotlightBatch.m_lightCount = 0;
				for (size_t iLight = 0; iLight < m_spotlights.size(); iLight++)
				{
					float4 lightUVRect = m_spotlights_screenRect[iLight];
					bool insideChunk = (lightUVRect.x < uvRect.z&& lightUVRect.y < uvRect.w&& lightUVRect.z > uvRect.x&& lightUVRect.w > uvRect.y);
					bool correctTexture = (m_spotlights[iLight]->m_srv_lightCookie.Get() == m_spotlight_cookieCollection[iTexture].Get());
					if (insideChunk && correctTexture)
					{
						// Transform to view space
						SpotlightBufferData data = m_spotlights[iLight]->m_data;
						data.viewMat = float4x4(DirectX::XMMatrixLookToLH(
							data.m_position,
							data.m_direction,
							float3::Up)).Transpose();

						// Set buffers
						m_cbuffer_spotlightBatch.m_lights[m_cbuffer_spotlightBatch.m_lightCount] = data;
						m_cbuffer_spotlightBatch.m_lightCount++;
					}
					// draw if batch is full or if last light
					bool isBufferFull = m_cbuffer_spotlightBatch.m_lightCount == LIGHTBATCH_COUNT;
					bool isLastLightAndBufferNotEmpty = (m_cbuffer_spotlightBatch.m_lightCount > 0 && iLight == m_spotlights.size() - 1);
					if (isBufferFull || isLastLightAndBufferNotEmpty)
					{
						// update lightbatch buffer
						m_cbuffer_spotlightBatch.updateBuffer();
						// Draw
						Graphics3D::Draw(6, 0);

						// reset light batch
						m_cbuffer_spotlightBatch.m_lightCount = 0;
					}
				}
			}

		}
	}
}

void Graphics::drawDeferredGammaCorrection()
{
	// Bind BackBuffer, DepthBuffer and viewport
	//Graphics3D::OMSetRenderTargets(1, m_backbufferRTV.GetAddressOf(), nullptr);
	Graphics3D::OMSetRenderTargets(1, m_deferredRTVs[DeferredResource::Deferred_Summarise_Gamma].GetAddressOf(), nullptr);
	Graphics3D::RSSetViewports(1, &m_viewport);

	// Bind States
	float blendFactor[4] = { 0 };
	Graphics3D::OMSetBlendState(m_commonStates->Opaque(), blendFactor, 0xffffffff);
	Graphics3D::OMSetDepthStencilState(m_commonStates->DepthNone(), 1);
	Graphics3D::RSSetState(m_commonStates->CullCounterClockwise());

	// Bind Shader
	m_shader_gammaCorrection.bindShadersAndLayout();

	// Bind Deferred Views
	Graphics3D::PSSetShaderResources(0, 1, m_deferredSRVs[DeferredResource::Deferred_Summarise_FXAA].GetAddressOf());

	// Bind Vertex Data
	m_vbuffer_quad.bind(0);
	Graphics3D::IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// Bind Constant Buffers
	m_cbuffer_screenCoords.set(float4(0, 0, 1, 1));
	m_cbuffer_screenCoords.updateBuffer();
	m_cbuffer_screenCoords.bindVS(0);
	m_cbuffer_screenSize.bindPS(0);
	m_cbuffer_gamma.bindPS(1);

	// Set Sampler
	ID3D11SamplerState* samplers[] = { m_commonStates->AnisotropicClamp() };
	Graphics3D::PSSetSamplers(0, 1, samplers);

	// Draw
	Graphics3D::Draw(6, 0);

	// Render back to backbuffer
}

void Graphics::drawDeferredSmallDepth()
{
	// Bind BackBuffer, DepthBuffer and viewport
	D3D11_VIEWPORT tempView;
	tempView = m_viewport;
	tempView.Height = tempView.Height / SMALLDEPTHSIZE;
	tempView.Width = tempView.Width / SMALLDEPTHSIZE;
	Graphics3D::OMSetRenderTargets(1, m_deferredRTVs[Deferred_SmallDepth].GetAddressOf(), NULL);
	Graphics3D::RSSetViewports(1, &tempView);

	// Bind States
	float blendFactor[4] = { 0 };
	Graphics3D::OMSetBlendState(m_commonStates->Opaque(), blendFactor, 0xffffffff);
	Graphics3D::OMSetDepthStencilState(m_DSS_DepthNoneAndStencilRead.Get(), 1);
	Graphics3D::RSSetState(m_commonStates->CullCounterClockwise());

	// Bind Shader
	m_shaderCollection[PipelineStateIdentifier::State_CopyDepth].bindShadersAndLayout();

	// Bind Deferred Views
	ID3D11ShaderResourceView* srvs[1] = { nullptr };
	srvs[0] = m_depthBufferSRV.Get();
	Graphics3D::PSSetShaderResources(0, 1, srvs);

	// Bind Vertex Data
	m_vbuffer_quad.bind(0);
	Graphics3D::IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// Bind Constant Buffers
	m_cbuffer_screenCoords.set(float4(0, 0, 1, 1));
	m_cbuffer_screenCoords.updateBuffer();
	m_cbuffer_screenCoords.bindVS(0);

	// Set Sampler
	ID3D11SamplerState* samplers[] = { m_commonStates->AnisotropicWrap() };
	Graphics3D::PSSetSamplers(0, 1, samplers);

	// Draw
	Graphics3D::Draw(6, 0);
}

void Graphics::drawOutlines()
{
	// outline
	PipelineInstanceBase* previousInstance = nullptr;
	PipelineState* previousState = nullptr;
	for (size_t i = 0; i < m_outlineRequests.size(); i++)
	{
		// clear stencil for each outline effect (reusability)
		Graphics3D::ClearDepthStencilView(m_depthBufferDSV.Get(), D3D11_CLEAR_STENCIL, 1, 0); // clear stencil
		std::shared_ptr<OutlineRequest> obj = m_outlineRequests[i];
		obj->m_draw = false;
		if (obj->getMeshType() == OutlineRequest::OMT_Mesh)
		{
			if (obj->isHidingBehindDepth())
			{
				// draw object onto the stencil which will mark a area the outline will not color
				m_pipelineStates[PipelineStateIdentifier::State_PreOutline_Cropped].bind(previousState);
				previousState = &m_pipelineStates[PipelineStateIdentifier::State_PreOutline_Cropped];
				PipelineInstance* instance_preOutline = &obj->getPipelineInstance_preOutline();
				instance_preOutline->bind(previousInstance);
				previousInstance = instance_preOutline;
				instance_preOutline->call();

				// draw object with thicklines and fixed color
				// outline color
				m_pipelineStates[PipelineStateIdentifier::State_Outline_DepthOn].bind(previousState); // Outlines will not be rendered behind geometry
				previousState = &m_pipelineStates[PipelineStateIdentifier::State_Outline_DepthOn];
				PipelineInstance* instance_outline = &obj->getPipelineInstance_outline();
				instance_outline->bind(previousInstance);
				previousInstance = instance_outline;
				instance_outline->call();
			}
			else
			{
				// draw object onto the stencil which will mark a area the outline will not color
				PipelineStateIdentifier stateID = obj->isFilled() ?
					PipelineStateIdentifier::State_PreOutline_Filled : // dont draw to stencil if object is behind other geometry (will create a filled effect)
					PipelineStateIdentifier::State_PreOutline_Cropped; // always draw to stencil

				m_pipelineStates[stateID].bind(previousState);
				previousState = &m_pipelineStates[stateID];
				PipelineInstance* instance_preOutline = &obj->getPipelineInstance_preOutline();
				instance_preOutline->bind(previousInstance);
				previousInstance = instance_preOutline;
				instance_preOutline->call();

				// draw object with thicklines and fixed color
				// outline color
				m_pipelineStates[PipelineStateIdentifier::State_Outline_DepthOff].bind(previousState);
				previousState = &m_pipelineStates[PipelineStateIdentifier::State_Outline_DepthOff];
				PipelineInstance* instance_outline = &obj->getPipelineInstance_outline();
				instance_outline->bind(previousInstance);
				previousInstance = instance_outline;
				instance_outline->call();
			}
		}
		else if (obj->getMeshType() == OutlineRequest::OMT_Animated)
		{
			if (obj->isHidingBehindDepth())
			{
				// draw object onto the stencil which will mark a area the outline will not color
				m_pipelineStates[PipelineStateIdentifier::State_PreAnimatedOutline_Cropped].bind(previousState);
				previousState = &m_pipelineStates[PipelineStateIdentifier::State_PreAnimatedOutline_Cropped];
				PipelineInstance* instance_preOutline = &obj->getPipelineInstance_preOutline();
				instance_preOutline->bind(previousInstance);
				previousInstance = instance_preOutline;
				instance_preOutline->call();

				// draw object with thicklines and fixed color
				// outline color
				m_pipelineStates[PipelineStateIdentifier::State_AnimatedOutline_DepthOn].bind(previousState); // Outlines will not be rendered behind geometry
				previousState = &m_pipelineStates[PipelineStateIdentifier::State_AnimatedOutline_DepthOn];
				PipelineInstance* instance_outline = &obj->getPipelineInstance_outline();
				instance_outline->bind(previousInstance);
				previousInstance = instance_outline;
				instance_outline->call();
			}
			else
			{
				// draw object onto the stencil which will mark a area the outline will not color
				PipelineStateIdentifier stateID = obj->isFilled() ?
					PipelineStateIdentifier::State_PreAnimatedOutline_Filled : // dont draw to stencil if object is behind other geometry (will create a filled effect)
					PipelineStateIdentifier::State_PreAnimatedOutline_Cropped; // always draw to stencil

				m_pipelineStates[stateID].bind(previousState);
				previousState = &m_pipelineStates[stateID];
				PipelineInstance* instance_preOutline = &obj->getPipelineInstance_preOutline();
				instance_preOutline->bind(previousInstance);
				previousInstance = instance_preOutline;
				instance_preOutline->call();

				// draw object with thicklines and fixed color
				// outline color
				m_pipelineStates[PipelineStateIdentifier::State_AnimatedOutline_DepthOff].bind(previousState);
				previousState = &m_pipelineStates[PipelineStateIdentifier::State_AnimatedOutline_DepthOff];
				PipelineInstance* instance_outline = &obj->getPipelineInstance_outline();
				instance_outline->bind(previousInstance);
				previousInstance = instance_outline;
				instance_outline->call();
			}
		}
	}
}

void Graphics::drawDeferredRefraction()
{
	// Copy Refraction to Summarise	
	lockDC();
	m_bpostProcess->SetEffect(DirectX::BasicPostProcess::Copy);
	m_bpostProcess->SetSourceTexture(m_deferredSRVs[DeferredResource::Deferred_Summarise].Get());
	unlockDC();
	Graphics3D::OMSetRenderTargets(1, m_deferredRTVs[DeferredResource::Deferred_Refraction].GetAddressOf(), NULL);
	lockDC();
	m_bpostProcess->Process(m_deviceContext.Get());
	unlockDC();

	// Draw minerals
	drawPipelineInstances(m_pipelineInstances[RenderingSection::RefractionRendering]);
}

void Graphics::drawShadows()
{
	if (m_spotlights.size() > 0 && m_useShadowMapping)
	{
		// Bind States
		float blendFactor[4] = { 0 };
		Graphics3D::OMSetBlendState(m_commonStates->Opaque(), blendFactor, 0xffffffff);
		Graphics3D::OMSetDepthStencilState(m_commonStates->DepthDefault(), 1);
		Graphics3D::RSSetState(m_commonStates->CullCounterClockwise());

		// Bind Shader
		m_shader_shadow.bindShadersAndLayout();

		for (size_t i = 0; i < m_spotlights.size(); i++)
		{
			if (m_spotlights[i]->m_useShadowMapping)
			{
				Graphics3D::ClearDepthStencilView(m_spotlights[i]->m_dsv_shadowMap.Get(), D3D11_CLEAR_DEPTH, 1, 0);

				// Bind BackBuffer, DepthBuffer
				Graphics3D::OMSetRenderTargets(0, nullptr, m_spotlights[i]->m_dsv_shadowMap.Get());

				// Viewport
				D3D11_TEXTURE2D_DESC tex2D_desc = Graphics3D::getTexture2DDescription(m_spotlights[i]->m_srv_shadowMap);
				D3D11_VIEWPORT viewport;
				viewport.Width = (FLOAT)tex2D_desc.Width;
				viewport.Height = (FLOAT)tex2D_desc.Height;
				viewport.MinDepth = 0.0f;
				viewport.MaxDepth = 1.0f;
				viewport.TopLeftX = 0;
				viewport.TopLeftY = 0;
				Graphics3D::RSSetViewports(1, &viewport);

				// Constant Buffers
				m_spotlights[i]->m_camera.updateBuffers();
				Graphics3D::VSSetConstantBuffers(1, 1, m_spotlights[i]->m_camera.getConstantBuffer_CameraMatrices().GetAddressOf());

				// Draw Shadow Instances
				std::vector<std::shared_ptr<PipelineInstanceBase>>& instances = m_spotlights[i]->m_renderingInstances;
				PipelineInstanceBase* previous = nullptr;
				for (size_t i = 0; i < instances.size(); i++)
				{
					instances[i]->bind(previous);
					instances[i]->call();
					instances[i]->m_draw = false;
					previous = instances[i].get();
				}
				m_spotlights[i]->m_renderingInstances.clear();
			}
		}
	}
}

void Graphics::drawDeferredDistanceFog()
{
	// Bind BackBuffer, DepthBuffer and viewport
	Graphics3D::OMSetRenderTargets(1, m_deferredRTVs[Deferred_Summarise].GetAddressOf(), NULL);
	Graphics3D::RSSetViewports(1, &m_viewport);

	// Bind States
	float blendFactor[4] = { 0 };
	Graphics3D::OMSetBlendState(m_commonStates->Additive(), blendFactor, 0xffffffff);
	Graphics3D::OMSetDepthStencilState(m_commonStates->DepthNone(), 1);
	Graphics3D::RSSetState(m_commonStates->CullCounterClockwise());


	// Bind Shader
	m_shaderCollection[PipelineStateIdentifier::State_Fog].bindShadersAndLayout();

	// Bind Deferred Views
	ID3D11ShaderResourceView* srvs[1] = { nullptr };
	srvs[0] = m_depthBufferSRV.Get();
	Graphics3D::PSSetShaderResources(0, 1, srvs);

	// Bind Vertex Data
	m_vbuffer_quad.bind(0);
	Graphics3D::IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// Bind Constant Buffers
	Graphics3D::PSSetConstantBuffers(4, 1, getActiveCamera().getConstantBuffer_CameraProjectionProperties().GetAddressOf());
	m_cbuffer_screenCoords.set(float4(0, 0, 1, 1));
	m_cbuffer_screenCoords.updateBuffer();
	m_cbuffer_screenCoords.bindVS(0);
	m_fogCbuffer.bindPS(0);

	// Set Sampler
	ID3D11SamplerState* samplers[] = { m_commonStates->PointClamp() };
	Graphics3D::PSSetSamplers(0, 1, samplers);

	// Draw
	Graphics3D::Draw(6, 0);
}

void Graphics::drawDeferredBloom()
{
	//Extract bright spots from screen
	lockDC();
	m_bpostProcess->SetEffect(DirectX::BasicPostProcess::BloomExtract);
	m_bpostProcess->SetBloomExtractParameter(m_bloomExtractParameter);
	unlockDC();

	Graphics3D::OMSetRenderTargets(1, m_bloomRTV[0].GetAddressOf(), nullptr);
	D3D11_TEXTURE2D_DESC tex2D_desc = Graphics3D::getTexture2DDescription(m_bloomRTV[0]);
	D3D11_VIEWPORT viewport;
	viewport.Width = (FLOAT)tex2D_desc.Width;
	viewport.Height = (FLOAT)tex2D_desc.Height;
	viewport.MinDepth = 0.0f;
	viewport.MaxDepth = 1.0f;
	viewport.TopLeftX = 0;
	viewport.TopLeftY = 0;
	Graphics3D::RSSetViewports(1, &viewport);

	lockDC();
	m_bpostProcess->SetSourceTexture(m_deferredSRVs[DeferredResource::Deferred_Summarise].Get());
	m_bpostProcess->Process(m_deviceContext.Get());
	unlockDC();

	//Blur the new image, horisontally
	lockDC();
	m_bpostProcess->SetEffect(DirectX::BasicPostProcess::BloomBlur);
	m_bpostProcess->SetBloomBlurParameters(true, m_bloomBlurSize, m_bloomExtractParameter);
	unlockDC();

	Graphics3D::OMSetRenderTargets(1, m_bloomRTV[1].GetAddressOf(), nullptr);
	tex2D_desc = Graphics3D::getTexture2DDescription(m_bloomRTV[1]);
	viewport.Width = (FLOAT)tex2D_desc.Width;
	viewport.Height = (FLOAT)tex2D_desc.Height;
	viewport.MinDepth = 0.0f;
	viewport.MaxDepth = 1.0f;
	viewport.TopLeftX = 0;
	viewport.TopLeftY = 0;
	Graphics3D::RSSetViewports(1, &viewport);

	lockDC();
	m_bpostProcess->SetSourceTexture(m_bloomSRV[0].Get());
	m_bpostProcess->Process(m_deviceContext.Get());
	unlockDC();

	//Blur the image again, vertically this time
	lockDC();
	m_bpostProcess->SetBloomBlurParameters(false, m_bloomBlurSize, m_bloomExtractParameter);
	unlockDC();

	ID3D11ShaderResourceView* nullsrv[] = { nullptr, nullptr };
	Graphics3D::PSSetShaderResources(0, 2, nullsrv); //No idea why this is needed

	Graphics3D::OMSetRenderTargets(1, m_bloomRTV[0].GetAddressOf(), nullptr);
	tex2D_desc = Graphics3D::getTexture2DDescription(m_bloomRTV[0]);
	viewport.Width = (FLOAT)tex2D_desc.Width;
	viewport.Height = (FLOAT)tex2D_desc.Height;
	viewport.MinDepth = 0.0f;
	viewport.MaxDepth = 1.0f;
	viewport.TopLeftX = 0;
	viewport.TopLeftY = 0;
	Graphics3D::RSSetViewports(1, &viewport);

	lockDC();
	m_bpostProcess->SetSourceTexture(m_bloomSRV[1].Get());
	m_bpostProcess->Process(m_deviceContext.Get());
	unlockDC();

	//Apply to backbuffer
	lockDC();
	m_dualpostProcess->SetEffect(DirectX::DualPostProcess::BloomCombine);
	m_dualpostProcess->SetBloomCombineParameters(m_bloomEffect, 1.f, m_bloomSaturation, 1.f);
	unlockDC();

	Graphics3D::OMSetRenderTargets(1, m_deferredRTVs[DeferredResource::Deferred_Summarise].GetAddressOf(), nullptr);
	tex2D_desc = Graphics3D::getTexture2DDescription(m_deferredRTVs[DeferredResource::Deferred_Summarise]);
	viewport.Width = (FLOAT)tex2D_desc.Width;
	viewport.Height = (FLOAT)tex2D_desc.Height;
	viewport.MinDepth = 0.0f;
	viewport.MaxDepth = 1.0f;
	viewport.TopLeftX = 0;
	viewport.TopLeftY = 0;
	Graphics3D::RSSetViewports(1, &viewport);

	lockDC();
	m_dualpostProcess->SetSourceTexture(m_deferredSRVs[DeferredResource::Deferred_Summarise].Get());
	m_dualpostProcess->SetSourceTexture2(m_bloomSRV[0].Get());
	unlockDC();

	lockDC();
	m_dualpostProcess->Process(m_deviceContext.Get(), m_setBlendStateFunction);
	unlockDC();

}

void Graphics::drawDeferredGlow()
{
	// Downsample emission texture
	drawViewOnRenderTarget(m_deferredSRVs[DeferredResource::Deferred_Emission], m_deferredRTVs[DeferredResource::Deferred_GlowVertical]);

	/* __ Step 1 (Horizontal Blur) __ */

	// Bind BackBuffer, DepthBuffer
	Graphics3D::OMSetRenderTargets(1, m_deferredRTVs[DeferredResource::Deferred_GlowHorizontal].GetAddressOf(), nullptr);

	// Viewport
	D3D11_TEXTURE2D_DESC tex2D_desc = Graphics3D::getTexture2DDescription(m_deferredRTVs[DeferredResource::Deferred_GlowHorizontal]);
	D3D11_VIEWPORT viewport;
	viewport.Width = (FLOAT)tex2D_desc.Width;
	viewport.Height = (FLOAT)tex2D_desc.Height;
	viewport.MinDepth = 0.0f;
	viewport.MaxDepth = 1.0f;
	viewport.TopLeftX = 0;
	viewport.TopLeftY = 0;
	Graphics3D::RSSetViewports(1, &viewport);

	// Bind States
	float blendFactor[4] = { 0 };
	Graphics3D::OMSetBlendState(m_commonStates->Opaque(), blendFactor, 0xffffffff);
	Graphics3D::OMSetDepthStencilState(m_commonStates->DepthNone(), 1);
	Graphics3D::RSSetState(m_commonStates->CullCounterClockwise());

	// Bind Shader
	m_shader_glowHorizontal.bindShadersAndLayout();

	// Bind Deferred Views
	Graphics3D::PSSetShaderResources(0, 1, m_deferredSRVs[DeferredResource::Deferred_GlowVertical].GetAddressOf());

	// Bind Vertex Data
	m_vbuffer_quad.bind(0);
	Graphics3D::IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// Bind Constant Buffers
	m_cbuffer_screenCoords.set(float4(0, 0, 1, 1));
	m_cbuffer_screenCoords.updateBuffer();
	m_cbuffer_screenCoords.bindVS(0);
	m_cbuffer_glowIntensity.bindPS(1);

	// Set Sampler
	ID3D11SamplerState* samplers[] = { m_commonStates->LinearClamp() };
	Graphics3D::PSSetSamplers(0, 1, samplers);

	// Draw
	Graphics3D::Draw(6, 0);

	/* __ STEP 2 (Vertical Blur) __ */

	Graphics3D::OMSetRenderTargets(1, m_deferredRTVs[DeferredResource::Deferred_GlowVertical].GetAddressOf(), nullptr);
	Graphics3D::PSSetShaderResources(0, 1, m_deferredSRVs[DeferredResource::Deferred_GlowHorizontal].GetAddressOf());
	m_shader_glowVertical.bindShadersAndLayout();
	Graphics3D::Draw(6, 0);

	// Add glow effect to final image
	drawViewOnRenderTarget_Additive(m_deferredSRVs[DeferredResource::Deferred_GlowVertical], m_deferredRTVs[DeferredResource::Deferred_Summarise]);
}

void Graphics::createDepthStencilStates()
{
	// Depth Default and Stencil Write
	{
		D3D11_DEPTH_STENCIL_DESC desc;
		desc.DepthEnable = true;
		desc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
		desc.DepthFunc = D3D11_COMPARISON_LESS;

		desc.StencilEnable = true;
		desc.StencilReadMask = 0xff;
		desc.StencilWriteMask = 0xff;

		desc.FrontFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;
		desc.FrontFace.StencilDepthFailOp = D3D11_STENCIL_OP_KEEP;
		desc.FrontFace.StencilPassOp = D3D11_STENCIL_OP_REPLACE;
		desc.FrontFace.StencilFunc = D3D11_COMPARISON_ALWAYS;

		desc.BackFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;
		desc.BackFace.StencilDepthFailOp = D3D11_STENCIL_OP_KEEP;
		desc.BackFace.StencilPassOp = D3D11_STENCIL_OP_REPLACE;
		desc.BackFace.StencilFunc = D3D11_COMPARISON_ALWAYS;

		HRESULT hr = m_device->CreateDepthStencilState(&desc, m_DSS_DepthDefaultAndStencilWrite.ReleaseAndGetAddressOf());
		if (FAILED(hr))
			ErrorLogger::logError("(Graphics::createDepthStencilStates) Failed creating depth stencil state! (Depth Default and Stencil Write)", hr);
	}

	// Pre Outline (filled)
	{
		D3D11_DEPTH_STENCIL_DESC desc;
		desc.DepthEnable = true; // false -> filled | true -> outcropped
		desc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
		desc.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;

		desc.StencilEnable = true;
		desc.StencilReadMask = 0xff;
		desc.StencilWriteMask = 0xff;

		desc.FrontFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;
		desc.FrontFace.StencilDepthFailOp = D3D11_STENCIL_OP_KEEP;
		desc.FrontFace.StencilPassOp = D3D11_STENCIL_OP_REPLACE;
		desc.FrontFace.StencilFunc = D3D11_COMPARISON_ALWAYS;

		desc.BackFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;
		desc.BackFace.StencilDepthFailOp = D3D11_STENCIL_OP_KEEP;
		desc.BackFace.StencilPassOp = D3D11_STENCIL_OP_REPLACE;
		desc.BackFace.StencilFunc = D3D11_COMPARISON_ALWAYS;

		HRESULT hr = m_device->CreateDepthStencilState(&desc, m_DSS_PreOutline_Filled.ReleaseAndGetAddressOf());
		if (FAILED(hr))
			ErrorLogger::logError("(Graphics::createDepthStencilStates) Failed creating depth stencil state! (Pre Outline, filled)", hr);
	}

	// Pre Outline (cropped)
	{
		D3D11_DEPTH_STENCIL_DESC desc;
		desc.DepthEnable = false; // false -> filled | true -> outcropped
		desc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
		desc.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;

		desc.StencilEnable = true;
		desc.StencilReadMask = 0xff;
		desc.StencilWriteMask = 0xff;

		desc.FrontFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;
		desc.FrontFace.StencilDepthFailOp = D3D11_STENCIL_OP_KEEP;
		desc.FrontFace.StencilPassOp = D3D11_STENCIL_OP_REPLACE;
		desc.FrontFace.StencilFunc = D3D11_COMPARISON_ALWAYS;

		desc.BackFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;
		desc.BackFace.StencilDepthFailOp = D3D11_STENCIL_OP_KEEP;
		desc.BackFace.StencilPassOp = D3D11_STENCIL_OP_REPLACE;
		desc.BackFace.StencilFunc = D3D11_COMPARISON_ALWAYS;

		HRESULT hr = m_device->CreateDepthStencilState(&desc, m_DSS_PreOutline_Cropped.ReleaseAndGetAddressOf());
		if (FAILED(hr))
			ErrorLogger::logError("(Graphics::createDepthStencilStates) Failed creating depth stencil state! (Pre Outline, cropped)", hr);
	}

	// Depth None and Stencil Read
	{
		D3D11_DEPTH_STENCIL_DESC desc;
		desc.DepthEnable = false;
		desc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
		desc.DepthFunc = D3D11_COMPARISON_LESS;

		desc.StencilEnable = true;
		desc.StencilReadMask = 0xff;
		desc.StencilWriteMask = 0xff;

		desc.FrontFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;
		desc.FrontFace.StencilDepthFailOp = D3D11_STENCIL_OP_KEEP;
		desc.FrontFace.StencilPassOp = D3D11_STENCIL_OP_KEEP;
		desc.FrontFace.StencilFunc = D3D11_COMPARISON_EQUAL;

		desc.BackFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;
		desc.BackFace.StencilDepthFailOp = D3D11_STENCIL_OP_KEEP;
		desc.BackFace.StencilPassOp = D3D11_STENCIL_OP_KEEP;
		desc.BackFace.StencilFunc = D3D11_COMPARISON_EQUAL;

		HRESULT hr = m_device->CreateDepthStencilState(&desc, m_DSS_DepthNoneAndStencilRead.ReleaseAndGetAddressOf());
		if (FAILED(hr))
			ErrorLogger::logError("(Graphics::createDepthStencilStates) Failed creating depth stencil state! (Depth None and Stencil Read)", hr);
	}

	// outline (always visible)
	{
		D3D11_DEPTH_STENCIL_DESC desc;
		desc.DepthEnable = false; // false -> draw outlines on top | true -> hide outlines when behind geometry
		desc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
		desc.DepthFunc = D3D11_COMPARISON_LESS;

		desc.StencilEnable = true;
		desc.StencilReadMask = 0xff;
		desc.StencilWriteMask = 0xff;

		desc.FrontFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;
		desc.FrontFace.StencilDepthFailOp = D3D11_STENCIL_OP_KEEP;
		desc.FrontFace.StencilPassOp = D3D11_STENCIL_OP_REPLACE;
		desc.FrontFace.StencilFunc = D3D11_COMPARISON_NOT_EQUAL;

		desc.BackFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;
		desc.BackFace.StencilDepthFailOp = D3D11_STENCIL_OP_KEEP;
		desc.BackFace.StencilPassOp = D3D11_STENCIL_OP_REPLACE;
		desc.BackFace.StencilFunc = D3D11_COMPARISON_NOT_EQUAL;

		HRESULT hr = m_device->CreateDepthStencilState(&desc, m_DSS_Outline_DepthOff.ReleaseAndGetAddressOf());
		if (FAILED(hr))
			ErrorLogger::logError("(Graphics::createDepthStencilStates) Failed creating depth stencil state! (outline, always visible)", hr);
	}

	// outline (hide in depth)
	{
		D3D11_DEPTH_STENCIL_DESC desc;
		desc.DepthEnable = true; // false -> draw outlines on top | true -> hide outlines when behind geometry
		desc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
		desc.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;

		desc.StencilEnable = true;
		desc.StencilReadMask = 0xff;
		desc.StencilWriteMask = 0xff;

		desc.FrontFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;
		desc.FrontFace.StencilDepthFailOp = D3D11_STENCIL_OP_KEEP;
		desc.FrontFace.StencilPassOp = D3D11_STENCIL_OP_REPLACE;
		desc.FrontFace.StencilFunc = D3D11_COMPARISON_NOT_EQUAL;

		desc.BackFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;
		desc.BackFace.StencilDepthFailOp = D3D11_STENCIL_OP_KEEP;
		desc.BackFace.StencilPassOp = D3D11_STENCIL_OP_REPLACE;
		desc.BackFace.StencilFunc = D3D11_COMPARISON_NOT_EQUAL;

		HRESULT hr = m_device->CreateDepthStencilState(&desc, m_DSS_Outline_DepthOn.ReleaseAndGetAddressOf());
		if (FAILED(hr))
			ErrorLogger::logError("(Graphics::createDepthStencilStates) Failed creating depth stencil state! (outline, hide in depth)", hr);
	}
}

HRESULT Graphics::createDirect2DContext()
{
	D2D1_FACTORY_OPTIONS fo = {};
#ifdef _DEBUG
	fo.debugLevel = D2D1_DEBUG_LEVEL_INFORMATION;
#endif
	HRESULT hr = D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, fo, m_2Dfactory.GetAddressOf());
	if (FAILED(hr))
	{
		ErrorLogger::logError("(Graphics::createDirect2DContext) Failed creating the 2DFactory!", hr);
	}

	// Step 2: create the 2D device
	HRESULT hr1 = m_2Dfactory->CreateDevice(m_dxdevice.Get(), m_2Ddevice.GetAddressOf());
	if (FAILED(hr1))
	{
		ErrorLogger::logError("(Graphics::createDirect2DContext) Failed creating the 2DDevice!", hr1);
	}

	return hr1;
}

std::string Graphics::toString(DeferredResource dr)
{
	static std::string strs[DeferredResource::NrOfDeferredViews] = {
		"Albedo",
		"Normal",
		"Roughness",
		"Metallicness",
		"Emission",
		"ViewPosition",
		"Refraction",
		"Reflections",
		"WorldPosition",
		"WorldNormal",
		"SSAO_blurred",
		"SSAO_blurred_minus_1",
		"GlowHorizontal",
		"GlowVertical",
		"SmallDepth",
		"VolumetricLight",
		"VolumetricLightBlurred",
		"VolumetricLightDepth",
		"Summarise",
		"FXAA",
		"GammaCorrection"
	};
	return strs[(int)dr];
}

Camera& Graphics::getCamera(size_t idx)
{
	return m_cameras[idx];
}

Camera& Graphics::getActiveCamera()
{
	return m_cameras[m_activeCamera];
}
