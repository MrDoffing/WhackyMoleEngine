#pragma once
#include "Windows.h"
#include "PipelineState.h"
#include "ShaderSet.h"
#include "SimpleDirectX.h"
#include "Camera.h"
#include "ResourceRepository.h"
#include "PointLight.h"
#include "Spotlight.h"
#include "DebugDraw.h"
#include "CullingTrees.h"
#include "DrawableOctree.h"
#include "SSAO.h"
#include "Outline.h"
#include "Graphics3D.h"
#include "ScreenMode.h"

// Forward declarations
class DebugDrawMagneticField;

#define CAMERA_COUNT 8

struct ScanningProperties {
	float3 origin;
	float timer = 0;
	float4 colorFront = float4(0, 0, 0.2f, 1);
	float4 colorSide = float4(0, 0.2f, 0, 1);
	float radiusMax = 0;
	float radiusMid = 0;
	float radiusMin = 0;
	float transparency = 0;
};

/* Manages DirectX resources and 3D rendering */
class Graphics
{
private: // --- PRIVATE VARIABLES ---

	struct FogCbuffer
	{
		float3 color = float3(1.f);
		float density = 0.14f;
		float minDistance = 0.32f;
		float maxThickness = 1.f;
		float2 cb_padding;
	};

	static Graphics m_this;
	HWND m_handlePtr = nullptr; // Window Handle
	ScreenMode m_screenMode = ScreenMode::Screen_Windowed;

	std::recursive_mutex m_mtx_deviceContext; //device context is not thread safe (https://docs.microsoft.com/en-us/windows/win32/direct3d11/overviews-direct3d-11-render-multi-thread-intro)
	bool m_DCLocked = false;

	// DirectX Resources
	Microsoft::WRL::ComPtr<ID3D11Device> m_device;
	Microsoft::WRL::ComPtr<ID3D11DeviceContext> m_deviceContext;

	Microsoft::WRL::ComPtr<IDXGIDevice> m_dxdevice;
	Microsoft::WRL::ComPtr<IDXGIAdapter> m_adapter;
	Microsoft::WRL::ComPtr<IDXGIFactory2> m_factory;

	Microsoft::WRL::ComPtr<IDXGISwapChain1> m_swapChain;
	Microsoft::WRL::ComPtr<ID3D11RenderTargetView> m_backbufferRTV;
	Microsoft::WRL::ComPtr<ID3D11DepthStencilView> m_depthBufferDSV;
	Microsoft::WRL::ComPtr<ID3D11DepthStencilView> m_DSV_viewspace;
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_depthBufferSRV;

	enum DeferredResource
	{
		Deferred_Albedo,
		Deferred_Normal,
		Deferred_Roughness,
		Deferred_Metallicness,
		Deferred_Emission,
		Deferred_ViewPosition,
		Deferred_Refraction,
		Deferred_AmbientOcclusionBlurred,
		Deferred_AmbientOcclusion,
		Deferred_GlowHorizontal,
		Deferred_GlowVertical,
		Deferred_SmallDepth,
		Deferred_VolumetricLight,
		Deferred_VolumetricLightBlurred,
		Deferred_VolumetricLightDepth,
		Deferred_Summarise,
		Deferred_Summarise_FXAA,
		Deferred_Summarise_Gamma,
		NrOfDeferredViews,
	};
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_deferredSRVs[DeferredResource::NrOfDeferredViews];
	Microsoft::WRL::ComPtr<ID3D11RenderTargetView> m_deferredRTVs[DeferredResource::NrOfDeferredViews];

	D3D11_VIEWPORT m_viewport = { 0 };

	// Basic resources and Post-Processing
	std::unique_ptr<DirectX::CommonStates> m_commonStates;
	std::unique_ptr<DirectX::BasicPostProcess> m_bpostProcess;
	std::unique_ptr<DirectX::DualPostProcess> m_dualpostProcess;
	Microsoft::WRL::ComPtr<ID3D11DepthStencilState> m_DSS_DepthDefaultAndStencilWrite;
	Microsoft::WRL::ComPtr<ID3D11DepthStencilState> m_DSS_DepthNoneAndStencilRead;
	Microsoft::WRL::ComPtr<ID3D11DepthStencilState> m_DSS_PreOutline_Cropped;
	Microsoft::WRL::ComPtr<ID3D11DepthStencilState> m_DSS_PreOutline_Filled;
	Microsoft::WRL::ComPtr<ID3D11DepthStencilState> m_DSS_Outline_DepthOn;
	Microsoft::WRL::ComPtr<ID3D11DepthStencilState> m_DSS_Outline_DepthOff;

	// Pipeline Rendering Data
	bool m_updatePipelineStates = true;
	ShaderSet m_shaderCollection[PipelineStateIdentifier::NrOfStates];
	PipelineState m_pipelineStates[PipelineStateIdentifier::NrOfStates];
	std::vector<std::shared_ptr<PipelineInstanceBase>> m_pipelineInstances[RenderingSection::NrOfRenderingSections];
	std::vector<std::shared_ptr<DrawableOctree<DrawableObject*>>> m_shadowRendering_octreeList;

	// Deferred Rendering shaders
	ShaderSet m_shader_deferredAmbient;
	ShaderSet m_shader_deferredPointLight;
	ShaderSet m_shader_deferredPointLight_volumetric;
	ShaderSet m_shader_deferred_volumetricDepth;
	ShaderSet m_shader_deferred_volumetricBlurring;
	ShaderSet m_shader_deferredSpotlight;
	ShaderSet m_shader_deferredCookieSpotlight;
	ShaderSet m_shader_deferredSpotlight_volymetricLight;
	ShaderSet m_shader_deferredSpotlight_shadowMap;
	ShaderSet m_shader_deferredCookieSpotlight_shadowMap;
	ShaderSet m_shader_deferredSpotlight_volymetricLight_shadowMap;

	// Light rendering
	std::vector<std::shared_ptr<DrawablePointLight>> m_pointLights;
	ConstantBuffer<PointLightBufferBatch> m_cbuffer_lightBatch;
	std::vector<std::shared_ptr<DrawableSpotlight>> m_spotlights;
	std::vector<Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>> m_spotlight_cookieCollection;
	ConstantBuffer<SpotlightBufferBatch> m_cbuffer_spotlightBatch;
	ConstantBuffer<SpotlightBufferData> m_cbuffer_spotlight;
	std::vector<std::vector<float4>> m_lightRectPasses;
	std::vector<float4> m_pointlights_screenRect;
	std::vector<float4> m_spotlights_screenRect;
	struct VolymetricLightSettings {
		int pointlight_samples = 6;
		int spotlight_samples = 10;
		float pointlight_fogIntensity = 0.35f;
		float spotlight_fogIntensity = 5.f;
		float absorbptionCoefficient_toEye = 0.2f;
		float absorbptionCoefficient_pointlight = 1.f;
		float absorbptionCoefficient_spotlight = 1.f;
		float scatteringDeltaDistance = 1.f;
		float4 fogColor = float4(1, 1, 1, 1);
	};
	ConstantBuffer<VolymetricLightSettings> m_cbuffer_volymetricLightSettings;
	const int m_lightRectWidth = 16;
	const int m_lightRectHeight = 9;
	bool m_drawLightHeatmap = false;
	bool m_drawSpotlightHeatmap = false;
	bool m_drawVolymetricLight = true;
	bool m_useShadowMapping = true;

	// Quick Model Rendering Data
	std::vector<std::shared_ptr<DebugDrawModelBatch>> m_debugDrawModelBatches;

	// Quick line drawing data
	DebugDrawLineBatch m_debugDrawLineBatch;

	// Quick Magnetic field
	std::vector<std::shared_ptr<DebugDrawMagneticField>> m_debugDrawMagneticFieldBatches;

	// Debug Draw SRV
	DebugDrawSRVs m_debugDrawSRVs;

	// Direct2D Resources
	Microsoft::WRL::ComPtr<ID2D1Factory7> m_2Dfactory;
	Microsoft::WRL::ComPtr<ID2D1Device6> m_2Ddevice;
	Microsoft::WRL::ComPtr<ID2D1DeviceContext6> m_2DdeviceContext;
	Microsoft::WRL::ComPtr<IDXGISurface> m_2Dsurface;
	Microsoft::WRL::ComPtr<ID2D1Bitmap1> m_2Dbitmap;
	Microsoft::WRL::ComPtr<IWICImagingFactory> m_WICImagingFactory;

	// DirectWrite Resources
	Microsoft::WRL::ComPtr<IDWriteFactory5> m_WriteFactory;

	// Other Resources
	ConstantBuffer<float4> m_cbuffer_screenSize;
	ConstantBuffer<float4> m_cbuffer_gamma;
	ConstantBuffer<float4> m_cbuffer_ambient;
	ConstantBuffer<float4> m_cbuffer_screenCoords; // xy coord top left, zw coord bottom right
	ConstantBuffer<float4> m_cbuffer_color;
	ConstantBuffer<float4> m_cbuffer_targetSize;
	VertexBuffer<float4> m_vbuffer_quad;
	ShaderSet m_shader_pasteSRV;
	ShaderSet m_shader_pasteColor;
	SSAO m_ssao;

	ShaderSet m_shader_shadow;

	// Terrain Mineral
	struct TerrainMineralProperties {
		float3 color = float3(0.1f, 0.6f, 1.0f); // base color
		float padding;
	};
	ConstantBuffer<TerrainMineralProperties> m_cbuffer_terrainMineralProperties;

	// Glow Resources
	struct GlowSettings {
		int size = 3;
		float gaussianDeviation = 0.28f;
		float2 padding;
	};
	ConstantBuffer<GlowSettings> m_cbuffer_glowIntensity;
	ShaderSet m_shader_glowHorizontal;
	ShaderSet m_shader_glowVertical;
	bool m_enableGlow = true;

	// SSAO Blur Resources (edge-aware bilateral blur)
	struct SSAOBlurSettings {
		int size = 2;
		float gaussianDeviation = 1.0f;
		float depthSigma = 0.5f;
		float normalPower = 8.0f;
	};
	ConstantBuffer<SSAOBlurSettings> m_cbuffer_ssaoBlur;
	ShaderSet m_shader_ssaoBlurHorizontal;
	ShaderSet m_shader_ssaoBlurVertical;

	//Bloom effect resources, move to own class? Feels overkill
	Microsoft::WRL::ComPtr<ID3D11RenderTargetView> m_bloomRTV[2];
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_bloomSRV[2];
	float m_bloomExtractParameter = 0.1f;
	float m_bloomBlurSize = 2.0f;
	float m_bloomEffect = 0.4f;
	float m_bloomSaturation = 0.7f;
	std::function<void()> m_setBlendStateFunction = [this]() {
		float blendFactor[4] = { 0 };
		m_deviceContext->OMSetBlendState(m_commonStates->Additive(), blendFactor, 0xffffffff);
		};
	bool m_bloomEnabled = true;

	// Outline Resources
	std::vector<std::shared_ptr<OutlineRequest>> m_outlineRequests;

	// FXAA resources
	bool m_enableFXAA = true;
	ShaderSet m_shader_FXAA;

	// Gamma Correction Resources
	float m_gamma = 2.2f;
	bool m_enableGammaCorrection = true;
	ShaderSet m_shader_gammaCorrection;

	// Scanning Effect Resources
	ConstantBuffer<ScanningProperties> m_cbuffer_scannerProperties;

	// Cameras
	Camera m_cameras[CAMERA_COUNT];
	int m_activeCamera = 0;

	// Settings
	bool m_vsync = true;
	DeferredResource m_renderingOverview = (DeferredResource)-1;

	// ImGui
	ImGuiContext* ctx = nullptr;
	bool m_imguiInitilized = false;

	// Fog
	ConstantBuffer<FogCbuffer> m_fogCbuffer;
	bool m_fogEnabled = false;

	// Moss Quality
	MossQualityChangedEvent::MossQualitySetting m_mossQuality = MossQualityChangedEvent::MossQualitySetting::high;

	// Editor Background
	struct EditorBackgroundCBuffer {
		float4 origin;
		float4 corners[4]; // top left, top right, bottom right, bottom left
	};
	ConstantBuffer<EditorBackgroundCBuffer> m_editorBackgroundCBuffer;
	bool m_renderEditorBackgroundAndGrid = false;

private:
	/* Private Internal Functions */
	HRESULT createDirect3DContext(HWND wndHandle);
	HRESULT createDirect2DContext();
	HRESULT createDirectWriteContext();
	HRESULT createIWICImagingFactory();
	HRESULT createBackBuffer(IDXGISwapChain1* swapChain);
	void createDepthBuffer(IDXGISwapChain1* swapChain);
	void createDeferredViews(IDXGISwapChain1* swapChain);
	void create2DRenderTarget(IDXGISwapChain1* swapChain);
	void createDepthStencilStates();
	void createResources();
	void createBloomResources(IDXGISwapChain1* swapChain);

	void initImGui(HWND handle);
	void freeImGui();

	/* Helper functions for drawing */
	void drawEditorBackground();
	void drawEditorGrid();
	void drawDeferredSSAO();
	void drawDeferredFXAA();
	void drawDeferredGammaCorrection();
	void drawDeferredBloom();
	void drawDeferredGlow();
	void drawDeferredSmallDepth();
	void drawOutlines();
	void drawDeferredRefraction();
	void drawDeferredDistanceFog();
	void drawPipelineInstances(std::vector<std::shared_ptr<PipelineInstanceBase>>& instances);
	static void filterRenderable(std::vector<std::shared_ptr<PipelineInstanceBase>>& instances);
	static void filterRenderable(std::vector<std::shared_ptr<DrawablePointLight>>& instances);
	static void filterRenderable(std::vector<std::shared_ptr<DrawableSpotlight>>& instances);
	static void filterRenderable(std::vector<std::shared_ptr<OutlineRequest>>& instances);
	static void filterRenderable(std::vector<std::shared_ptr<DrawableOctree<DrawableObject*>>>& instances);
	static void sortPipelineInstances(std::vector<std::shared_ptr<PipelineInstanceBase>>& instances);
	void clearRenderingResources(float4 color);

	// Shadow Renering Functions
	void setupShadowRendering();
	void drawShadows();

	// Light Rendering Functions
	void setupLightRendering();
	void drawDeferredStepTwo();
	void drawDeferredAmbient();
	void drawDeferredPointLights();
	void drawDeferredPointLights_volumetric();
	void drawDeferredSpotlights();
	void drawDeferredVolumetricFog();
	void drawDeferredVolumetricBlurring();
	void drawDeferredVolumetricDepth();
	void drawDeferredPointLightHeatmap();
	void drawDeferredSpotlightHeatmap();

	void drawSpotlights_batch();
	void drawSpotlights_batch_cookie();
	void drawSpotlights_batch_volymetric();
	void drawSpotlights_shadowMap();
	void drawSpotlights_shadowMap_cookie();
	void drawSpotlights_shadowMap_volymetric();

	// --- Rendering Setup ---
	/* Create shaders for pipeline states */
	void createShaders();
	/* Recreates pipeline states */
	void updatePipelineStates();
	void clearPipelineStates();

	// Quick Draw
	/* push instances in quick draw list to rendering system */
	void pushDebugModelListToCallStack();

	/* Transform deferred stage enum to string */
	std::string toString(DeferredResource dr);

private: /* --- PRIVATE FUNCTIONS --- */
	/* Private External Functions (not used by owner) */
	friend class D3DGame; // D3DGame class may use private functions
	friend class D3DServer; // D3DServer class may use private functions

	void initialize(HWND handle);
	void initialiseBasic(HWND handle);

	// --- Window settings ---
	/*
	* General method for switching screen mode.
	* 'width' and 'height' parameters sets screen size but may be overrided by method.
	*/
	void setScreenMode(HWND handle, ScreenMode mode, UINT width, UINT height);
	/* Sets swapchains fullscreen state */
	void setFullscreen(bool state);
	/* Returns swapchains fullscreen state */
	bool isFullscreen() const;
	/* Changes window to borderless style */
	bool SetWindowStyle_Borderless(HWND handle);
	/* Changes window to windowed style */
	bool SetWindowStyle_Windowed(HWND handle);

	// --- Rendering ---
	/* Clears back buffer, depthstencil buffer and all deferred views */
	void newFrame();
	void newFrameBasic();
	/* Swap the backbuffer */
	void present();
	/* Binds and draws all pipeline states and instances. First step in deferred rendering. */
	void drawPipelineStates();
	/* Binds back buffer, depth buffer and default viewport */
	void bindBackAndDepthBuffer();

	/* Update resources */
	void updateResources(float dt);

	// --- Debugging ---
	/* Displays imgui window for changing rendering settings */
	void imgui_properties_settings();
public: // --- PUBLIC FUNCTIONS ---
	static Graphics* getInstance();
	static ID3D11Device* getDevice();
	static void lockDC();
	static void unlockDC();
	static ID3D11DeviceContext* getDeviceContext();
	static ID2D1DeviceContext6* get2DdeviceContext();
	static IDWriteFactory5* getDirectWriteFactory();
	static ID2D1Factory* get2Dfactory();
	static IWICImagingFactory* getWICImagingFactory();
	static bool IsImGuiInitilized();

	/*
	Resizes swapchain and recreates back buffer and depth buffer
	Only call this method when in window event message WM_SIZE.
	*/
	void resize(UINT width, UINT height);
	void requestResize(UINT width, UINT height);

	/* Returns current screen mode */
	ScreenMode getScreenMode() const;

	/* Returns camera in specified slot. Keyword 'CAMERA_COUNT' specifies maximum number of cameras. */
	Camera& getCamera(size_t idx);
	Camera& getActiveCamera();
	/* Sets active camera. Rendering system renders from the active camera */
	void setActiveCameraIndex(size_t idx);
	size_t getActiveCameraIndex() const;

	/* Returns swapchain buffer width and height */
	DirectX::XMINT2 getScreenSize() const;
	/* Returns window size (including menu bar) */
	DirectX::XMINT2 getWindowSize() const;
	/* Return windows client width and height (windows drawing area) */
	DirectX::XMINT2 getClientSize() const;

	// Rendering
	/* Push draw instance to rendering system */
	void pushPipelineInstance(std::shared_ptr<PipelineInstanceBase> instance, RenderingSection section);
	/* Push draw instance to rendering system, overriding the sort value */
	void pushPipelineInstance(std::shared_ptr<PipelineInstanceBase> instance, float distanceToCamera, RenderingSection section);
	/* Push light instance to rendering system */
	void pushLight(std::shared_ptr<DrawablePointLight> light);
	void pushLight(std::shared_ptr<DrawableSpotlight> light);
	/* Push outline draw instance to rendering system */
	void pushOutlineRequest(std::shared_ptr<OutlineRequest> request);

	void pushDrawableOctree(std::shared_ptr<DrawableOctree<DrawableObject*>> octree);

	/* Create request to draw model, using parameter data. Should be used for debug purposes. */
	bool debugDraw_model(std::string fbxName, float3 position, DirectX::SimpleMath::Quaternion rotation, float3 scale, Color color);
	bool debugDraw_model(std::string fbxName, const float4x4& worldMatrix, Color color);
	/* Create request to draw line, using parameter data. Should be used for debug purposes. */
	void debugDraw_line(float3 startPosition, float3 endPosition, float3 color);
	/* Create request to draw srv at target location. Should be used for debug purposes. */
	void debugDraw_srv(const Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>& srv, float2 topLeftUV = float2(0, 0), float2 bottomRightUV = float2(1, 1));
	/* Create request to draw background srv at target location. Should be used for debug purposes. */
	void debugDraw_srvOnBackground(const Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>& srv, float2 topLeftUV = float2(0, 0), float2 bottomRightUV = float2(1, 1));

	/* Draw bounding box shape using debug draw calls */
	void debugDraw_boundingBox(const DirectX::BoundingBox& bb, float3 color);
	void debugDraw_boundingOrientedBox(const DirectX::BoundingOrientedBox& bb, float3 color);
	/* Draw frustum shape using debug draw calls */
	void debugDraw_frustum(const DirectX::BoundingFrustum& bf, float3 color);
	/* Draw tree shape using debug draw calls */
	template<typename TYPE>
	void debugDraw_cullingTree(BaseNode<TYPE>* node, float4x4 worldMatrix = float4x4::Identity);
	/* Draw tree shape using debug draw calls. Color nodes green, yellow or red depending on containment type by frustum */
	template<typename TYPE>
	void debugDraw_cullingTree(BaseNode<TYPE>* node, const DirectX::BoundingFrustum& bf, float4x4 worldMatrix = float4x4::Identity);
	template<typename TYPE>
	void debugDraw_cullingTree(BaseNode<TYPE>* node, float3 rayPosition, float3 rayDirection, float4x4 worldMatrix = float4x4::Identity);

	bool debugDraw_magneticField(std::string fbxName, float3 position, DirectX::SimpleMath::Quaternion rotation, float3 scale, float3 color);
	bool debugDraw_magneticField(std::string fbxName, const float4x4& worldMatrix, float3 color);

	/* Draws input SRV directly to the backbuffer */
	void drawViewOnRenderTarget(const Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>& srv, Microsoft::WRL::ComPtr<ID3D11RenderTargetView>& rtv, float2 topLeftUV = float2(0, 0), float2 bottomRightUV = float2(1, 1));
	void drawViewOnRenderTarget_Additive(const Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>& srv, Microsoft::WRL::ComPtr<ID3D11RenderTargetView>& rtv, float2 topLeftUV = float2(0, 0), float2 bottomRightUV = float2(1, 1));
	void drawColoredRectangle(float2 uvBegin, float2 uvEnd, float4 color, bool additive = false);

	/* Settings functions */
	void setFxaaEnabled(bool state);
	bool getFxaaEnabled() const;

	void setVsyncEnabled(bool state);
	bool getVsyncEnabled() const;

	void setBloomEnabled(bool state);
	bool getBloomEnabled() const;

	void setVolymetricLight(bool state);
	bool getVolymetricLight() const;

	void setShadowMappingEnabled(bool state);
	bool getShadowMappingEnabled() const;

	void setSSAOquality(std::wstring setting);
	std::wstring getSSAOquality() const;

	void setMossQuality(MossQualityChangedEvent::MossQualitySetting quality);
	MossQualityChangedEvent::MossQualitySetting getMossQuality();

	void setEditorBackgroundAndGrid(bool state);

	void setFov(float value);
	void setFov(float value, size_t cameraID);

	void setFogColor(float3 color);

	ConstantBuffer<ScanningProperties>& getScanningPropertiesBuffer();

	~Graphics();
};

template<typename TYPE>
inline void Graphics::debugDraw_cullingTree(BaseNode<TYPE>* node, float4x4 worldMatrix)
{
	DirectX::BoundingOrientedBox bob;
	DirectX::BoundingOrientedBox::CreateFromBoundingBox(bob, node->getBoundingBox());
	bob.Transform(bob, worldMatrix);
	Graphics::getInstance()->debugDraw_boundingOrientedBox(bob, float3(1.f));

	for (size_t i = 0; i < node->getBranches().size(); i++)
	{
		BaseNode<TYPE>* childNode = node->getBranches()[i].get();
		debugDraw_cullingTree(childNode, worldMatrix);
	}
}

template<typename TYPE>
inline void Graphics::debugDraw_cullingTree(BaseNode<TYPE>* node, const DirectX::BoundingFrustum& bf, float4x4 worldMatrix)
{
	DirectX::BoundingOrientedBox bob;
	DirectX::BoundingOrientedBox::CreateFromBoundingBox(bob, node->getBoundingBox());
	bob.Transform(bob, worldMatrix);

	DirectX::ContainmentType ctype = bf.Contains(bob);
	float3 color;
	switch (ctype)
	{
	case DirectX::DISJOINT:
		color = float3(1, 0, 0); // red
		break;
	case DirectX::INTERSECTS:
		color = float3(1, 1, 0); // yellow
		break;
	case DirectX::CONTAINS:
		color = float3(0, 1, 0); // green
		break;
	}
	bob.Extents = float3(bob.Extents) * 0.99f;
	Graphics::getInstance()->debugDraw_boundingOrientedBox(bob, color);

	if (ctype == DirectX::INTERSECTS)
	{
		for (size_t i = 0; i < node->getBranches().size(); i++)
		{
			BaseNode<TYPE>* childNode = node->getBranches()[i].get();
			debugDraw_cullingTree(childNode, bf, worldMatrix);
		}
	}
}

template<typename TYPE>
inline void Graphics::debugDraw_cullingTree(BaseNode<TYPE>* node, float3 rayPosition, float3 rayDirection, float4x4 worldMatrix)
{
	DirectX::BoundingOrientedBox bob;
	DirectX::BoundingOrientedBox::CreateFromBoundingBox(bob, node->getBoundingBox());
	bob.Transform(bob, worldMatrix);

	float rayDistance = 9999;
	bool intersection = bob.Intersects(rayPosition, rayDirection, rayDistance);
	float3 color = (intersection ? float3(1, 1, 0) : float3(1, 0, 0));

	bob.Extents = float3(bob.Extents) * 0.99f;
	Graphics::getInstance()->debugDraw_boundingOrientedBox(bob, color);

	if (intersection)
	{
		for (size_t i = 0; i < node->getBranches().size(); i++)
		{
			BaseNode<TYPE>* childNode = node->getBranches()[i].get();
			debugDraw_cullingTree(childNode, rayPosition, rayDirection, worldMatrix);
		}
	}
}
