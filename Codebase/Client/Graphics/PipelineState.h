#pragma once
#include "ShaderSet.h"
#include "SimpleDirectX.h"

/* Class for managing bounded dx11 resources */
template <typename STRUCT> struct ResourceRegister
{
	STRUCT resource;
	UINT slot;
	ResourceRegister(const STRUCT& _resource, UINT _slot)
	{
		resource = _resource;
		slot = _slot;
	}
};

/* Manages list of ResourceRegisters. Simplifies adding/replacing and checking resources. */
template<typename STRUCT> class ResourceRegisterList {
private:
	std::vector<ResourceRegister<STRUCT>> m_resourceBindings;
public:
	size_t size() const;
	/* Adds resource to list. Replaces other resource if they bind to the same slot. */
	void set(ResourceRegister<STRUCT> resource);
	/* Clear list */
	void clear();

	/* Returns true if bounded resource already exists in list */
	bool exists(const ResourceRegister<STRUCT>& r) const;

	ResourceRegister<STRUCT>& operator[](const size_t& idx);
};

enum RenderingSection
{
	OpaqueRendering,
	PostFirstDeferredRendering,
	ViewspaceRendering,
	RefractionRendering,
	PostDeferredRendering,
	LateRendering,
	NrOfRenderingSections
};
static std::string RenderingSectionToString(RenderingSection section)
{
	std::string strs[RenderingSection::NrOfRenderingSections] = {
		"Opaque", "ViewspaceRendering", "PostDeferred", "LateDeferred"
	};
	return strs[(int)section];
}

enum PipelineStage
{
	Stage_Vertex,
	Stage_Hull,
	Stage_Domain,
	Stage_Geometry,
	Stage_Fragment,
	NrOfStages
};
std::string toString(PipelineStage stage);

enum PipelineStateIdentifier
{
	State_Model,
	State_ModelInViewspace,
	State_ModelScanning,
	State_ModelInstancing,
	State_MarchingCubes,
	State_MarchingCubesMineral,
	State_MarchingCubeScanning,
	State_LineBatch,
	State_PasteSRV,
	State_SSAO,
	State_CopyDepth,
	State_Particles,
	State_PreOutline_Cropped,
	State_PreOutline_Filled,
	State_PreAnimatedOutline_Cropped,
	State_PreAnimatedOutline_Filled,
	State_Outline_DepthOn,
	State_Outline_DepthOff,
	State_AnimatedOutline_DepthOn,
	State_AnimatedOutline_DepthOff,
	State_Mineral,
	State_Animation,
	State_AnimationInViewspace,
	State_AnimationScanning,
	State_Fog,
	State_EditorBackground,
	State_EditorGrid,
	State_TerrainMineralAmbient,
	State_TerrainMineralPointLights,
	State_TerrainMineralSpotlights,
	State_TerrainMineralSpotlightsWithCookie,
	NrOfStates
};

/* Bind sampler state to pipeline stage */
static void PipeBindSamplerResource(
	ResourceRegister<Microsoft::WRL::ComPtr<ID3D11SamplerState>>& resource, PipelineStage stage)
{
	auto deviceContext = GetDeviceContext();
	switch (stage)
	{
	case Stage_Vertex:
		deviceContext->VSSetSamplers(resource.slot, 1, resource.resource.GetAddressOf());
		break;
	case Stage_Hull:
		deviceContext->HSSetSamplers(resource.slot, 1, resource.resource.GetAddressOf());
		break;
	case Stage_Domain:
		deviceContext->DSSetSamplers(resource.slot, 1, resource.resource.GetAddressOf());
		break;
	case Stage_Geometry:
		deviceContext->GSSetSamplers(resource.slot, 1, resource.resource.GetAddressOf());
		break;
	case Stage_Fragment:
		deviceContext->PSSetSamplers(resource.slot, 1, resource.resource.GetAddressOf());
		break;
	}
}
/* Bind constant buffer to pipeline stage */
static void PipeBindConstantBufferResource(
	ResourceRegister< Microsoft::WRL::ComPtr<ID3D11Buffer>>& resource, PipelineStage stage)
{
	auto deviceContext = GetDeviceContext();
	switch (stage)
	{
	case Stage_Vertex:
		deviceContext->VSSetConstantBuffers(resource.slot, 1, resource.resource.GetAddressOf());
		break;
	case Stage_Hull:
		deviceContext->HSSetConstantBuffers(resource.slot, 1, resource.resource.GetAddressOf());
		break;
	case Stage_Domain:
		deviceContext->DSSetConstantBuffers(resource.slot, 1, resource.resource.GetAddressOf());
		break;
	case Stage_Geometry:
		deviceContext->GSSetConstantBuffers(resource.slot, 1, resource.resource.GetAddressOf());
		break;
	case Stage_Fragment:
		deviceContext->PSSetConstantBuffers(resource.slot, 1, resource.resource.GetAddressOf());
		break;
	}
}
/* Bind shader view to pipeline stage */
static void PipeBindShaderViewResource(
	ResourceRegister< Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>>& resource, PipelineStage stage)
{
	auto deviceContext = GetDeviceContext();
	switch (stage)
	{
	case Stage_Vertex:
		deviceContext->VSSetShaderResources(resource.slot, 1, resource.resource.GetAddressOf());
		break;
	case Stage_Hull:
		deviceContext->HSSetShaderResources(resource.slot, 1, resource.resource.GetAddressOf());
		break;
	case Stage_Domain:
		deviceContext->DSSetShaderResources(resource.slot, 1, resource.resource.GetAddressOf());
		break;
	case Stage_Geometry:
		deviceContext->GSSetShaderResources(resource.slot, 1, resource.resource.GetAddressOf());
		break;
	case Stage_Fragment:
		deviceContext->PSSetShaderResources(resource.slot, 1, resource.resource.GetAddressOf());
		break;
	}
}

/* Part of the rendering system. Defines rendering settings for a type of object */
class PipelineState
{
public:
	// Render Targets (D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT)
	std::vector<Microsoft::WRL::ComPtr<ID3D11RenderTargetView>> m_renderTargetViews;

	// Depth Stencil View
	Microsoft::WRL::ComPtr<ID3D11DepthStencilView> m_depthStencilView;
	UINT m_stencilRef = 1u;

	// Viewport
	D3D11_VIEWPORT m_viewport = D3D11_VIEWPORT();

	// Samplers (D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT)
	ResourceRegisterList<Microsoft::WRL::ComPtr<ID3D11SamplerState>> m_samplers[PipelineStage::NrOfStages];

	// Constant buffers (D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT)
	ResourceRegisterList<Microsoft::WRL::ComPtr<ID3D11Buffer>> m_cbuffers[PipelineStage::NrOfStages];

	// Shader Resource Views (D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT)
	ResourceRegisterList<Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>> m_SRVs[PipelineStage::NrOfStages];

	// Primitive Type
	D3D_PRIMITIVE_TOPOLOGY m_primitiveTopology =
		D3D_PRIMITIVE_TOPOLOGY::D3D10_PRIMITIVE_TOPOLOGY_TRIANGLELIST;

	// BlendState 
	struct BlendStateResource
	{
		Microsoft::WRL::ComPtr<ID3D11BlendState> blendState;
		float blendFactor[4] = { 0 };
		UINT sampleMask = 0xffffffff;
		bool operator==(const BlendStateResource& other)
		{
			return (blendState.Get() == other.blendState.Get() &&
				(memcmp(blendFactor, other.blendFactor, sizeof(float) * 4) == 0) &&
				sampleMask == other.sampleMask);
		}
		void reset() {
			blendState.Reset();
			blendFactor[0] = 0, blendFactor[1] = 0, blendFactor[2] = 0, blendFactor[3] = 0;
			sampleMask = 0xffffffff;
		}
	};
	BlendStateResource m_blendStateResource;

	// Depth State
	Microsoft::WRL::ComPtr<ID3D11DepthStencilState> m_depthState;

	// Rasterizer State
	Microsoft::WRL::ComPtr<ID3D11RasterizerState> m_rasterizerState;

	// Shaders InputLayout VS HS DS GS PS
	Microsoft::WRL::ComPtr<ID3D11InputLayout> m_inputLayout;
	Microsoft::WRL::ComPtr<ID3D11VertexShader> m_shader_vertex;
	Microsoft::WRL::ComPtr<ID3D11HullShader> m_shader_hull;
	Microsoft::WRL::ComPtr<ID3D11DomainShader> m_shader_domain;
	Microsoft::WRL::ComPtr<ID3D11GeometryShader> m_shader_geometry;
	Microsoft::WRL::ComPtr<ID3D11PixelShader> m_shader_pixel;

public:
	PipelineState();

	// -- Helper Functions --

	void addRenderTargetView(Microsoft::WRL::ComPtr<ID3D11RenderTargetView> RTV);

	void clearRenderTargetViews();

	void setDepthStencilView(Microsoft::WRL::ComPtr<ID3D11DepthStencilView> DSV);

	void setViewport(D3D11_VIEWPORT viewport);

	void setSamplerState(
		UINT slot, Microsoft::WRL::ComPtr<ID3D11SamplerState> sampler, PipelineStage stage);

	void setConstantBuffer(
		UINT slot, Microsoft::WRL::ComPtr<ID3D11Buffer> cbuffer, PipelineStage stage);

	void setShaderResourceView(
		UINT slot, Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> SRV, PipelineStage stage);

	void setPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY topology);

	void setShader(ShaderSet& shaderSet);

	void setBlendState(Microsoft::WRL::ComPtr<ID3D11BlendState> blendState, float blendFactor[4],
		UINT sampleMask = 0xffffffff);

	void setDepthState(Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depthState);

	void setStencilRef(UINT stencilRef = 1u);

	void setRasterizerState(Microsoft::WRL::ComPtr<ID3D11RasterizerState> rasterizerState);

public:
	// -- Important Class Methods --

	void reset();

	/* Bind all resources to the GPU */
	void bind();
	void bind(PipelineState* previousState);
};

/*
 Simple container for drawable instances used in the rendering system.
 Contains data for instance rendering state.
*/
class RenderBase {
public:
	// Rendering system variables
	bool m_draw = false; // specifies if to be drawn this frame
	bool m_bound = false; // specifies if bounded to rendering system
};

/* Part of the rendering system. Defines rendering data for an instance of an object */
class PipelineInstanceBase : public RenderBase {
public:
	PipelineStateIdentifier m_stateIdentifier = (PipelineStateIdentifier)-1; // PipelineState to use when rendering
	float m_sortFactor = -1; // value the rendering system use to sort with (Default set as PipelineStateIdentifier)

	// Constant buffers (D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT)
	ResourceRegisterList<Microsoft::WRL::ComPtr<ID3D11Buffer>> m_cbuffers[PipelineStage::NrOfStages];

	// Shader Resource Views (D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT)
	ResourceRegisterList<Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>> m_SRVs[PipelineStage::NrOfStages];

	// Vertex Buffers (D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT)
	struct VertexResource
	{
		Microsoft::WRL::ComPtr<ID3D11Buffer> vbuffer;
		UINT stride = 0, offset = 0;
		bool operator==(const VertexResource& other) const
		{
			return (vbuffer == other.vbuffer && stride == other.stride &&
				offset == other.offset);
		}
	};
	ResourceRegisterList<VertexResource> m_vbufferResources;

	// Index buffer
	struct IndexBufferResource {
		Microsoft::WRL::ComPtr<ID3D11Buffer> ibuffer;
		DXGI_FORMAT format = DXGI_FORMAT_R32_UINT;
		UINT offset = 0;
		bool operator==(const IndexBufferResource& other)
		{
			return (ibuffer.Get() == other.ibuffer.Get() && format == other.format &&
				offset == other.offset);
		}
	};
	IndexBufferResource m_ibufferResource;

public:
	void setConstantBuffer(
		UINT slot, Microsoft::WRL::ComPtr<ID3D11Buffer> cbuffer, PipelineStage stage);

	void setShaderResourceView(
		UINT slot, Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> SRV, PipelineStage stage);

	void setVertexBuffer(
		UINT slot, Microsoft::WRL::ComPtr<ID3D11Buffer> vbuffer, UINT stride, UINT offset = 0);
	template <typename STRUCT>
	void setVertexBuffer(UINT slot, Microsoft::WRL::ComPtr<ID3D11Buffer> vbuffer, UINT offset = 0);
	template <typename STRUCT>
	void setVertexBuffer(UINT slot, VertexBuffer<STRUCT>& vbufferClass, UINT offset = 0);

	void bind();
	void bind(PipelineInstanceBase* previousState);
	virtual void call() = 0;

	PipelineInstanceBase(PipelineStateIdentifier stateIdentifier);
};

/*
 * Part of the rendering system.
 * Defines rendering data for an instance of an object.
 * Will be rendered using the standard draw call (DeviceContext::Draw())
*/
class PipelineInstance : public PipelineInstanceBase
{
public:
	UINT m_vertexCount = 0, m_vertexOffset = 0;

public:
	void setVertexDrawCall(UINT vertexCount, UINT vertexOffset = 0);

	void call() override;


	PipelineInstance(PipelineStateIdentifier stateIdentifier);
};

/*
 * Part of the rendering system.
 * Defines rendering data for an instance of an object.
 * Will be rendered using the Indexed draw call (DeviceContext::DrawIndexed())
*/
class PipelineIndexInstance : public PipelineInstanceBase
{
public:
	UINT m_indexCount = 0;
	UINT m_startIndexLocation = 0;
	INT m_baseVertexLocation = 0;

public:
	void setIndexBuffer(Microsoft::WRL::ComPtr<ID3D11Buffer> ibuffer, DXGI_FORMAT format = DXGI_FORMAT_R32_UINT, UINT offset = 0);
	void setIndexBuffer(IndexBuffer& ibuffer, UINT offset = 0);

	void setIndexDrawCall(UINT indexCount, UINT startIndexLocation = 0, INT baseVertexLocation = 0);

	void call() override;

	PipelineIndexInstance(PipelineStateIdentifier stateIdentifier);
};

/*
Part of the rendering system.
Defines rendering data for an instance of an object.
Will be rendered using the instanced draw call (DeviceContext::DrawInstanced())
*/
class PipelineInstancingInstance : public PipelineInstanceBase
{
public:
	UINT m_vertexCountPerInstance = 0;
	UINT m_instanceCount = 0;
	UINT m_startVertexLocation = 0;
	UINT m_startInstanceLocation = 0;

public:
	void setInstancedDrawCall(UINT vertexCountPerInstance, UINT instanceCount, UINT startVertexLocation = 0, UINT startInstanceLocation = 0);

	void call() override;

	PipelineInstancingInstance(PipelineStateIdentifier stateIdentifier);
};

template <typename STRUCT>
inline void PipelineInstanceBase::setVertexBuffer(
	UINT slot, Microsoft::WRL::ComPtr<ID3D11Buffer> vbuffer, UINT offset)
{
	VertexResource res;
	res.vbuffer = vbuffer;
	res.stride = sizeof(STRUCT);
	res.offset = offset;
	m_vbufferResources.set(ResourceRegister<VertexResource>(res, slot));
}

template <typename STRUCT>
inline void PipelineInstanceBase::setVertexBuffer(
	UINT slot, VertexBuffer<STRUCT>& vbufferClass, UINT offset)
{
	VertexResource res;
	res.vbuffer = vbufferClass;
	res.stride = sizeof(STRUCT);
	res.offset = offset;
	m_vbufferResources.set(ResourceRegister<VertexResource>(res, slot));
}

template<typename STRUCT>
inline size_t ResourceRegisterList<STRUCT>::size() const
{
	return m_resourceBindings.size();
}

template<typename STRUCT>
inline void ResourceRegisterList<STRUCT>::set(ResourceRegister<STRUCT> resource)
{
	// check if already exists
	for (size_t i = 0; i < m_resourceBindings.size(); i++)
	{
		if (m_resourceBindings[i].slot == resource.slot) 
		{
			// update resource binding
			m_resourceBindings[i].resource = resource.resource;
			return;
		}
	}
	// create new resource binding
	m_resourceBindings.push_back(resource);
}

template<typename STRUCT>
inline void ResourceRegisterList<STRUCT>::clear()
{
	m_resourceBindings.clear();
}

template<typename STRUCT>
inline bool ResourceRegisterList<STRUCT>::exists(const ResourceRegister<STRUCT>& r) const
{
	for (size_t i = 0; i < m_resourceBindings.size(); i++)
	{
		if (m_resourceBindings[i].slot == r.slot && m_resourceBindings[i].resource == r.resource)
			return true;
	}
	return false;
}

template<typename STRUCT>
inline ResourceRegister<STRUCT>& ResourceRegisterList<STRUCT>::operator[](const size_t& idx)
{
	return m_resourceBindings[idx];
}
