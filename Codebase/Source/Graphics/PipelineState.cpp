#include "pch.h"
#include "PipelineState.h"
#include "ErrorLogger.h"
#include "ShaderSet.h"

PipelineState::PipelineState()
{
}

void PipelineState::addRenderTargetView(Microsoft::WRL::ComPtr<ID3D11RenderTargetView> RTV)
{
	m_renderTargetViews.push_back(RTV);
}

void PipelineState::clearRenderTargetViews()
{
	m_renderTargetViews.clear();
}

void PipelineState::setDepthStencilView(Microsoft::WRL::ComPtr<ID3D11DepthStencilView> DSV)
{
	m_depthStencilView = DSV;
}

void PipelineState::setViewport(D3D11_VIEWPORT viewport) { m_viewport = viewport; }

void PipelineState::setSamplerState(
	UINT slot, Microsoft::WRL::ComPtr<ID3D11SamplerState> sampler, PipelineStage stage)
{
	m_samplers[stage].set(ResourceRegister<Microsoft::WRL::ComPtr<ID3D11SamplerState>>(sampler, slot));
}

void PipelineInstanceBase::setConstantBuffer(
	UINT slot, Microsoft::WRL::ComPtr<ID3D11Buffer> cbuffer, PipelineStage stage)
{
	m_cbuffers[stage].set(ResourceRegister<Microsoft::WRL::ComPtr<ID3D11Buffer>>(cbuffer, slot));
}

void PipelineInstanceBase::setShaderResourceView(
	UINT slot, Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> SRV, PipelineStage stage)
{
	m_SRVs[stage].set(ResourceRegister<Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>>(SRV, slot));
}

void PipelineState::setConstantBuffer(
	UINT slot, Microsoft::WRL::ComPtr<ID3D11Buffer> cbuffer, PipelineStage stage)
{
	m_cbuffers[stage].set(ResourceRegister<Microsoft::WRL::ComPtr<ID3D11Buffer>>(cbuffer, slot));
}

void PipelineState::setShaderResourceView(
	UINT slot, Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> SRV, PipelineStage stage)
{
	m_SRVs[stage].set(ResourceRegister<Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>>(SRV, slot));
}

void PipelineInstanceBase::setVertexBuffer(
	UINT slot, Microsoft::WRL::ComPtr<ID3D11Buffer> vbuffer, UINT stride, UINT offset)
{
	VertexResource res;
	res.vbuffer = vbuffer;
	res.stride = stride;
	res.offset = offset;
	m_vbufferResources.set(ResourceRegister<VertexResource>(res, slot));
}

void PipelineInstance::setVertexDrawCall(UINT vertexCount, UINT vertexOffset)
{
	m_vertexCount = vertexCount;
	m_vertexOffset = vertexOffset;
}

void PipelineInstance::call()
{
	lockDC();
	GetDeviceContext()->Draw(m_vertexCount, m_vertexOffset);
	unlockDC();
}

PipelineInstance::PipelineInstance(PipelineStateIdentifier stateIdentifier) : PipelineInstanceBase(stateIdentifier) {}

void PipelineState::setPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY topology)
{
	m_primitiveTopology = topology;
}

void PipelineState::setShader(ShaderSet& shaderSet)
{
	m_inputLayout = shaderSet.getInputLayout();
	m_shader_vertex = shaderSet.getVertexShader();
	m_shader_hull.Reset();	 // ShaderSet dont manage this
	m_shader_domain.Reset(); // ShaderSet dont manage this
	m_shader_geometry = shaderSet.getGeometryShader();
	m_shader_pixel = shaderSet.getPixelShader();
}

void PipelineState::setBlendState(
	Microsoft::WRL::ComPtr<ID3D11BlendState> blendState, float blendFactor[4], UINT sampleMask)
{
	m_blendStateResource.blendState = blendState;
	memcpy(m_blendStateResource.blendFactor, blendFactor, sizeof(float) * 4);
	m_blendStateResource.sampleMask = sampleMask;
}

void PipelineState::setDepthState(Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depthState)
{
	m_depthState = depthState;
}

void PipelineState::setStencilRef(UINT stencilRef)
{
	m_stencilRef = stencilRef;
}

void PipelineState::setRasterizerState(
	Microsoft::WRL::ComPtr<ID3D11RasterizerState> rasterizerState)
{
	m_rasterizerState = rasterizerState;
}

void PipelineState::reset()
{
	m_renderTargetViews.clear();
	m_depthStencilView.Reset();
	m_viewport = D3D11_VIEWPORT();
	for (size_t i = 0; i < PipelineStage::NrOfStages; i++)
	{
		m_samplers->clear();
		m_cbuffers->clear();
		m_SRVs->clear();
	}
	m_primitiveTopology = D3D_PRIMITIVE_TOPOLOGY::D3D10_PRIMITIVE_TOPOLOGY_TRIANGLELIST; // Standard
	m_blendStateResource.reset();
	m_depthState.Reset();
	m_rasterizerState.Reset();
	m_inputLayout.Reset();
	m_shader_vertex.Reset();
	m_shader_hull.Reset();
	m_shader_domain.Reset();
	m_shader_geometry.Reset();
	m_shader_pixel.Reset();
}

void PipelineState::bind()
{
	lockDC();
	auto deviceContext = GetDeviceContext();

	// RenderTarget & DepthStencilView
	UINT renderTargetCount = (UINT)min(m_renderTargetViews.size(), D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT);
	ID3D11RenderTargetView* rtvs[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT] = { nullptr };
	for (size_t i = 0; i < renderTargetCount; i++)
		rtvs[i] = m_renderTargetViews[i].Get();
	deviceContext->OMSetRenderTargets(
		renderTargetCount, rtvs, m_depthStencilView.Get());

	// viewports
	deviceContext->RSSetViewports(1, &m_viewport);

	// Samplers
	for (size_t stage = 0; stage < PipelineStage::NrOfStages; stage++)
		for (size_t i = 0; i < m_samplers[stage].size(); i++)
			PipeBindSamplerResource(m_samplers[stage][i], (PipelineStage)stage);

	// Constant Buffers
	for (size_t stage = 0; stage < PipelineStage::NrOfStages; stage++)
		for (size_t i = 0; i < m_cbuffers[stage].size(); i++)
			PipeBindConstantBufferResource(m_cbuffers[stage][i], (PipelineStage)stage);

	// Shader Resource Views
	for (size_t stage = 0; stage < PipelineStage::NrOfStages; stage++)
		for (size_t i = 0; i < m_SRVs[stage].size(); i++)
			PipeBindShaderViewResource(m_SRVs[stage][i], (PipelineStage)stage);

	// Primitive Topology
	deviceContext->IASetPrimitiveTopology(m_primitiveTopology);

	// Blend State
	deviceContext->OMSetBlendState(m_blendStateResource.blendState.Get(),
		m_blendStateResource.blendFactor, m_blendStateResource.sampleMask);

	// Depth State
	deviceContext->OMSetDepthStencilState(m_depthState.Get(), m_stencilRef);

	// Rasterizer State
	deviceContext->RSSetState(m_rasterizerState.Get());

	// Shader InputLayout VS HS DS GS PS
	deviceContext->IASetInputLayout(m_inputLayout.Get());
	deviceContext->VSSetShader(m_shader_vertex.Get(), nullptr, 0);
	deviceContext->HSSetShader(m_shader_hull.Get(), nullptr, 0);
	deviceContext->DSSetShader(m_shader_domain.Get(), nullptr, 0);
	deviceContext->GSSetShader(m_shader_geometry.Get(), nullptr, 0);
	deviceContext->PSSetShader(m_shader_pixel.Get(), nullptr, 0);

	unlockDC();
}

void PipelineState::bind(PipelineState* previousState)
{
	if (previousState == nullptr)
	{
		bind();
		return;
	}

	lockDC();
	auto deviceContext = GetDeviceContext();

	// RenderTarget & DepthStencilView
	if (m_renderTargetViews != previousState->m_renderTargetViews || m_depthStencilView.Get() != previousState->m_depthStencilView.Get())
	{
		UINT renderTargetCount = (UINT)min(m_renderTargetViews.size(), D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT);
		ID3D11RenderTargetView* rtvs[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT] = { nullptr };
		for (size_t i = 0; i < renderTargetCount; i++)
			rtvs[i] = m_renderTargetViews[i].Get();
		deviceContext->OMSetRenderTargets(
			renderTargetCount, rtvs, m_depthStencilView.Get());
	}

	// viewports
	if (m_viewport != previousState->m_viewport)
		deviceContext->RSSetViewports(1, &m_viewport);

	// Samplers
	for (size_t stage = 0; stage < PipelineStage::NrOfStages; stage++)
		for (size_t i = 0; i < m_samplers[stage].size(); i++)
			if (!previousState->m_samplers[stage].exists(m_samplers[stage][i]))
				PipeBindSamplerResource(m_samplers[stage][i], (PipelineStage)stage);

	// Constant Buffers
	for (size_t stage = 0; stage < PipelineStage::NrOfStages; stage++)
		for (size_t i = 0; i < m_cbuffers[stage].size(); i++)
			if (!previousState->m_cbuffers[stage].exists(m_cbuffers[stage][i]))
				PipeBindConstantBufferResource(m_cbuffers[stage][i], (PipelineStage)stage);

	// Shader Resource Views
	for (size_t stage = 0; stage < PipelineStage::NrOfStages; stage++)
		for (size_t i = 0; i < m_SRVs[stage].size(); i++)
			if (!previousState->m_SRVs[stage].exists(m_SRVs[stage][i]))
				PipeBindShaderViewResource(m_SRVs[stage][i], (PipelineStage)stage);

	// Primitive Topology
	if (m_primitiveTopology != previousState->m_primitiveTopology)
		deviceContext->IASetPrimitiveTopology(m_primitiveTopology);

	// Blend State
	if (!(m_blendStateResource == previousState->m_blendStateResource))
		deviceContext->OMSetBlendState(m_blendStateResource.blendState.Get(),
			m_blendStateResource.blendFactor, m_blendStateResource.sampleMask);

	// Depth State
	if (m_depthState.Get() != previousState->m_depthState.Get())
		deviceContext->OMSetDepthStencilState(m_depthState.Get(), m_stencilRef);

	// Rasterizer State
	if (m_rasterizerState.Get() != previousState->m_rasterizerState.Get())
		deviceContext->RSSetState(m_rasterizerState.Get());

	// Shader InputLayout VS HS DS GS PS
	if (m_inputLayout.Get() != previousState->m_inputLayout.Get())
		deviceContext->IASetInputLayout(m_inputLayout.Get());

	if (m_shader_vertex.Get() != previousState->m_shader_vertex.Get())
		deviceContext->VSSetShader(m_shader_vertex.Get(), nullptr, 0);

	if (m_shader_hull.Get() != previousState->m_shader_hull.Get())
		deviceContext->HSSetShader(m_shader_hull.Get(), nullptr, 0);

	if (m_shader_domain.Get() != previousState->m_shader_domain.Get())
		deviceContext->DSSetShader(m_shader_domain.Get(), nullptr, 0);

	if (m_shader_geometry.Get() != previousState->m_shader_geometry.Get())
		deviceContext->GSSetShader(m_shader_geometry.Get(), nullptr, 0);

	if (m_shader_pixel.Get() != previousState->m_shader_pixel.Get())
		deviceContext->PSSetShader(m_shader_pixel.Get(), nullptr, 0);

	unlockDC();
}

std::string toString(PipelineStage stage)
{
	std::string strs[PipelineStage::NrOfStages] = {
		"Vertex", "Hull","Domain","Geometry", "Fragment"
	};
	return strs[(int)stage];
}

void PipelineInstanceBase::bind()
{
	lockDC();
	auto deviceContext = GetDeviceContext();

	// Constant Buffers
	for (size_t stage = 0; stage < PipelineStage::NrOfStages; stage++)
		for (size_t i = 0; i < m_cbuffers[stage].size(); i++)
			PipeBindConstantBufferResource(m_cbuffers[stage][i], (PipelineStage)stage);

	// Shader Resource Views
	for (size_t stage = 0; stage < PipelineStage::NrOfStages; stage++)
		for (size_t i = 0; i < m_SRVs[stage].size(); i++)
			PipeBindShaderViewResource(m_SRVs[stage][i], (PipelineStage)stage);

	// Vertex Buffers
	for (size_t i = 0; i < m_vbufferResources.size(); i++)
	{
		deviceContext->IASetVertexBuffers(m_vbufferResources[i].slot, 1,
			m_vbufferResources[i].resource.vbuffer.GetAddressOf(), &m_vbufferResources[i].resource.stride,
			&m_vbufferResources[i].resource.offset);
	}

	// Index Buffer
	deviceContext->IASetIndexBuffer(m_ibufferResource.ibuffer.Get(), m_ibufferResource.format, m_ibufferResource.offset);
	
	unlockDC();
}

void PipelineInstanceBase::bind(PipelineInstanceBase* previousState)
{
	if (previousState == nullptr)
	{
		bind();
		return;
	}

	lockDC();
	auto deviceContext = GetDeviceContext();

	// Constant Buffers
	for (size_t stage = 0; stage < PipelineStage::NrOfStages; stage++)
		for (size_t i = 0; i < m_cbuffers[stage].size(); i++)
			if (!previousState->m_cbuffers[stage].exists(m_cbuffers[stage][i]))
				PipeBindConstantBufferResource(m_cbuffers[stage][i], (PipelineStage)stage);

	// Shader Resource Views
	for (size_t stage = 0; stage < PipelineStage::NrOfStages; stage++)
		for (size_t i = 0; i < m_SRVs[stage].size(); i++)
			if (!previousState->m_SRVs[stage].exists(m_SRVs[stage][i]))
				PipeBindShaderViewResource(m_SRVs[stage][i], (PipelineStage)stage);

	// Vertex Buffers
	for (size_t i = 0; i < m_vbufferResources.size(); i++)
	{
		if (!previousState->m_vbufferResources.exists(m_vbufferResources[i]))
		{
			deviceContext->IASetVertexBuffers(m_vbufferResources[i].slot, 1,
				m_vbufferResources[i].resource.vbuffer.GetAddressOf(), &m_vbufferResources[i].resource.stride,
				&m_vbufferResources[i].resource.offset);
		}
	}

	// Index Buffer
	if (!(m_ibufferResource == previousState->m_ibufferResource))
		deviceContext->IASetIndexBuffer(m_ibufferResource.ibuffer.Get(), m_ibufferResource.format, m_ibufferResource.offset);
	unlockDC();
}

PipelineInstanceBase::PipelineInstanceBase(PipelineStateIdentifier stateIdentifier)
{
	m_stateIdentifier = stateIdentifier;
	m_sortFactor = (float)stateIdentifier; // default sort on PipelineState identifier 
}

void PipelineIndexInstance::setIndexBuffer(Microsoft::WRL::ComPtr<ID3D11Buffer> ibuffer, DXGI_FORMAT format, UINT offset)
{
	m_ibufferResource.ibuffer = ibuffer;
	m_ibufferResource.format = format;
	m_ibufferResource.offset = offset;
}

void PipelineIndexInstance::setIndexBuffer(IndexBuffer& ibuffer, UINT offset)
{
	m_ibufferResource.ibuffer = ibuffer;
	m_ibufferResource.format = ibuffer.getFormat();
	m_ibufferResource.offset = offset;
}

void PipelineIndexInstance::setIndexDrawCall(UINT indexCount, UINT startIndexLocation, INT baseVertexLocation)
{
	m_indexCount = indexCount;
	m_startIndexLocation = startIndexLocation;
	m_baseVertexLocation = baseVertexLocation;
}

void PipelineIndexInstance::call()
{
	lockDC();
	GetDeviceContext()->DrawIndexed(m_indexCount, m_startIndexLocation, m_baseVertexLocation);
	unlockDC();
}

PipelineIndexInstance::PipelineIndexInstance(PipelineStateIdentifier stateIdentifier) : PipelineInstanceBase(stateIdentifier)
{

}

void PipelineInstancingInstance::setInstancedDrawCall(UINT vertexCountPerInstance, UINT instanceCount, UINT startVertexLocation, UINT startInstanceLocation)
{
	m_vertexCountPerInstance = vertexCountPerInstance;
	m_instanceCount = instanceCount;
	m_startVertexLocation = startVertexLocation;
	m_startInstanceLocation = startInstanceLocation;
}

void PipelineInstancingInstance::call()
{
	lockDC();
	GetDeviceContext()->DrawInstanced(m_vertexCountPerInstance, m_instanceCount, m_startVertexLocation, m_startInstanceLocation);
	unlockDC();
}

PipelineInstancingInstance::PipelineInstancingInstance(PipelineStateIdentifier stateIdentifier) : PipelineInstanceBase(stateIdentifier)
{

}
