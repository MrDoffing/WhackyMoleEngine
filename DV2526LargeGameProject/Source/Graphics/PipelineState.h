#pragma once
#include "GlobalNamespaces.h"
#include "ShaderSet.h"
#include "SimpleDirectX.h"
#include <CommonStates.h>

template <typename STRUCT> struct ResourceRegister {
	Microsoft::WRL::ComPtr<STRUCT> resource;
	UINT slot;
	bool operator==(const ResourceRegister<STRUCT>& other) {
		return (resource.Get() == other.resource.Get() && slot == other.slot);
	}
	ResourceRegister(Microsoft::WRL::ComPtr<STRUCT>& _ptr, UINT _slot) {
		resource = _ptr;
		slot = _slot;
	}
};

enum RenderingSection { ShadowRendering, OpaqueRendering, AlphaRendering, NrOfRenderingSections };
enum PipelineStage {
	Stage_Vertex,
	Stage_Hull,
	Stage_Domain,
	Stage_Geometry,
	Stage_Fragment,
	NrOfStages
};
enum PipelineStateIdentifier {
	State_Vertex_Shadow,
	State_Model_Material,
	State_Terrain_Color,
	NrOfStates
};

static void PipeBindSamplerResource(
	ResourceRegister<ID3D11SamplerState>& resource, PipelineStage stage) {
	auto deviceContext = GetDeviceContext();
	switch (stage) {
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
static void PipeBindConstantBufferResource(
	ResourceRegister<ID3D11Buffer>& resource, PipelineStage stage) {
	auto deviceContext = GetDeviceContext();
	switch (stage) {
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
static void PipeBindShaderViewResource(
	ResourceRegister<ID3D11ShaderResourceView>& resource, PipelineStage stage) {
	auto deviceContext = GetDeviceContext();
	switch (stage) {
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

class PipelineState {
public:
	// Render Target (Standard? May use custom render targets)
	// (D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT)
	Microsoft::WRL::ComPtr<ID3D11RenderTargetView> m_renderTargetView;

	// Depth On/Off (Standard?)
	Microsoft::WRL::ComPtr<ID3D11DepthStencilView> m_depthStencilView;

	// Viewport (standard?)
	// D3D11_VIEWPORT m_viewports[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT];
	D3D11_VIEWPORT m_viewport;

	// Samplers (D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT)
	vector<ResourceRegister<ID3D11SamplerState>> m_samplers[PipelineStage::NrOfStages];

	// Constant buffers (D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT)
	vector<ResourceRegister<ID3D11Buffer>> m_cbuffers[PipelineStage::NrOfStages];

	// Shader Resource Views (D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT)
	vector<ResourceRegister<ID3D11ShaderResourceView>> m_SRVs[PipelineStage::NrOfStages];

	// Primitive Type
	D3D_PRIMITIVE_TOPOLOGY m_primitiveTopology =
		D3D_PRIMITIVE_TOPOLOGY::D3D10_PRIMITIVE_TOPOLOGY_TRIANGLELIST;

	// BlendState (Enum: Opaque, AlphaBlend, Additive, Subtractive, Multiply, NonPremultiplied)
	//enum BlendState {
	//	Blend_Opaque,
	//	Blend_AlphaBlend,
	//	Blend_Additive,
	//	Blend_Subtractive,
	//	Blend_Mutliply,
	//	Blend_NonPremultiplied
	//};
	struct BlendStateResource {
		Microsoft::WRL::ComPtr<ID3D11BlendState> blendState;
		float blendFactor[4] = { 0 };
		UINT sampleMask = 0xffffffff;
		bool operator==(const BlendStateResource& other) {
			return (blendState.Get() == other.blendState.Get() &&
					(memcmp(blendFactor, other.blendFactor, sizeof(float) * 4) == 0) &&
					sampleMask == other.sampleMask);
		}
	};
	BlendStateResource m_blendStateResource;

	// Depth State (Enum: None, Default, Read)
	//enum DepthState { Depth_None, Depth_Default, Depth_Read };
	Microsoft::WRL::ComPtr<ID3D11DepthStencilState> m_depthState;

	// Rasterizer State (Enum: CullCounterClockwise, CullNone, Wireframe)
	//enum RasterizerState { CullCounterClockwise, CullClockwise, CullNone, Wireframe };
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

	/*  */
	void setRenderTargetView(Microsoft::WRL::ComPtr<ID3D11RenderTargetView> RTV);

	/*  */
	void setDepthStencilView(Microsoft::WRL::ComPtr<ID3D11DepthStencilView> DSV);

	/*  */
	void setViewport(D3D11_VIEWPORT viewport);

	/*  */
	void setSamplerState(
		UINT slot, Microsoft::WRL::ComPtr<ID3D11SamplerState> sampler, PipelineStage stage);

	/*  */
	void setConstantBuffer(
		UINT slot, Microsoft::WRL::ComPtr<ID3D11Buffer> cbuffer, PipelineStage stage);

	/*  */
	void setShaderResourceView(
		UINT slot, Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> SRV, PipelineStage stage);

	/* Defines primitive topology used for bound vertex buffer */
	void setPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY topology);

	/* Sets inputlayout and VS, HS, DS, GS and PS shaders contained in the ShaderSet class */
	void setShader(ShaderSet& shaderSet);

	/*  */
	void setBlendState(Microsoft::WRL::ComPtr<ID3D11BlendState> blendState, float blendFactor[4],
		UINT sampleMask = 0xffffffff);

	/*  */
	void setDepthState(Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depthState);

	/*  */
	void setRasterizerState(Microsoft::WRL::ComPtr<ID3D11RasterizerState> rasterizerState);

public:
	// -- Important Class Methods --

	/* Bind all resources to the GPU */
	void bind();
	void bind(PipelineState& previousState);
};

template <typename STRUCT>
bool existsIn(ResourceRegister<STRUCT>& r, vector<ResourceRegister<STRUCT>>& arr) {
	for (size_t i = 0; i < arr.size(); i++) {
		if (arr[i] == r)
			return true;
	}
	return false;
}

class PipelineInstance {
public:
	bool m_draw = false;
	bool m_bound = false;
	PipelineStateIdentifier m_stateIdentifier = (PipelineStateIdentifier)-1;

	// Constant buffers (D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT)
	vector<ResourceRegister<ID3D11Buffer>> m_cbuffers[PipelineStage::NrOfStages];

	// Shader Resource Views (D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT)
	vector<ResourceRegister<ID3D11ShaderResourceView>> m_SRVs[PipelineStage::NrOfStages];

	// Vertex Buffers VS (D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT)
	struct VertexBufferResource {
		Microsoft::WRL::ComPtr<ID3D11Buffer> vbuffer;
		UINT stride = 0, offset = 0;
		UINT slot = 0;
		bool operator==(const VertexBufferResource& other) {
			return (vbuffer.Get() == other.vbuffer.Get() && stride == other.stride &&
					offset == other.offset && slot == other.slot);
		}
	};
	vector<VertexBufferResource> m_vbufferResources;
	UINT m_vertexCount = 0, m_vertexOffset = 0;

public:
	/*  */
	void setConstantBuffer(
		UINT slot, Microsoft::WRL::ComPtr<ID3D11Buffer> cbuffer, PipelineStage stage);

	/*  */
	void setShaderResourceView(
		UINT slot, Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> SRV, PipelineStage stage);

	/*  */
	void setVertexBuffer(
		UINT slot, Microsoft::WRL::ComPtr<ID3D11Buffer> vbuffer, UINT stride, UINT offset = 0);
	template <typename STRUCT>
	void setVertexBuffer(UINT slot, Microsoft::WRL::ComPtr<ID3D11Buffer> vbuffer, UINT offset = 0);
	template <typename STRUCT>
	void setVertexBuffer(UINT slot, VertexBuffer<STRUCT> vbufferClass, UINT offset = 0);
	void setVertexDrawCall(UINT vertexCount, UINT vertexOffset = 0);


	void bind();
	void bind(PipelineInstance& previousState);
	void call();

	PipelineInstance(PipelineStateIdentifier stateIdentifier);
};

class SortablePipelineInstance : public PipelineInstance {
public:
	float m_sortFactor = 0;
	void setAlphaSortFactor(float sortFactor);
};

template <typename STRUCT>
inline void PipelineInstance::setVertexBuffer(
	UINT slot, Microsoft::WRL::ComPtr<ID3D11Buffer> vbuffer, UINT offset) {
	VertexBufferResource res;
	res.vbuffer = vbuffer;
	res.stride = sizeof(STRUCT);
	res.offset = offset;
	res.slot = slot;
	m_vbufferResources.push_back(res);
}

template <typename STRUCT>
inline void PipelineInstance::setVertexBuffer(
	UINT slot, VertexBuffer<STRUCT> vbufferClass, UINT offset) {
	VertexBufferResource res;
	res.vbuffer = vbufferClass;
	res.stride = sizeof(STRUCT);
	res.offset = offset;
	res.slot = slot;
	m_vbufferResources.push_back(res);
}
