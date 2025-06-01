#include "pch.h"
#include "DebugDraw.h"
#include "Graphics.h"
#include "MeshRepository.h"

size_t DebugDrawModelBatch::getCapacity() const
{
	return m_vbuffer_instancing.size();
}

std::string DebugDrawModelBatch::getMeshName() const
{
	return m_name;
}

bool DebugDrawModelBatch::load(std::string fbxName)
{
	m_meshResource = MeshRepository::getInstance()->get(fbxName, true);
	m_name = fbxName;

	return true;
}

void DebugDrawModelBatch::add(float3 position, DirectX::SimpleMath::Quaternion rotation, float3 scale, Color color)
{
	Transformation transformation;
	transformation.setPosition(position);
	transformation.setRotation(rotation);
	transformation.setScale(scale);
	add(transformation.getMatrix(), color);
}

void DebugDrawModelBatch::add(const float4x4& worldMatrix, Color color)
{
	ModelInstanceBuffer* instanceBuffer = nullptr;
	// get instance
	if (drawCalls < m_vbuffer_instancing.size())
	{
		// take instance reference
		instanceBuffer = &m_vbuffer_instancing[drawCalls];
	}
	else
	{
		// create new instance
		m_vbuffer_instancing.resize(m_vbuffer_instancing.size() + 1);
		instanceBuffer = &m_vbuffer_instancing.back();
	}
	// increment call count
	drawCalls++;
	// set instance
	instanceBuffer->worldMatrix = worldMatrix.Transpose();
	instanceBuffer->invTraWorldMatrix = worldMatrix.Invert(); // double transpose
	instanceBuffer->color = color.getRGBA();
}

void DebugDrawModelBatch::draw()
{
	if (m_meshResource.isLoaded()) {
		// shrink to fit
		if (m_vbuffer_instancing.size() != drawCalls)
			m_vbuffer_instancing.resize(drawCalls);

		// Fill draw instance
		m_vbuffer_instancing.updateBuffer();
		m_pipeInstance_instancing->m_vbufferResources.clear();
		m_meshResource.get().fillPipelineInstance(*m_pipeInstance_instancing.get());
		m_pipeInstance_instancing->setVertexBuffer(2, m_vbuffer_instancing);
		m_pipeInstance_instancing->m_instanceCount = (UINT)drawCalls;
		m_pipeInstance_instancing->m_startInstanceLocation = 0;
		// Push draw instance
		Graphics::getInstance()->pushPipelineInstance(m_pipeInstance_instancing, RenderingSection::OpaqueRendering);
	}
	// reset calls
	drawCalls = 0;
}

bool DebugDrawModelBatch::operator==(const std::string& str) const
{
	return m_name == str;
}

size_t DebugDrawLineBatch::getCapacity() const
{
	return m_vbuffer_lines.size() / 2;
}

void DebugDrawLineBatch::add(float3 startPosition, float3 endPosition, float3 color)
{
	// check capacity and increase if necessary
	size_t capacity = m_vbuffer_lines.size() / 2;
	if (m_lineCount >= capacity)
		m_vbuffer_lines.resize((capacity + 1) * 2);
	// set instance
	size_t idx = m_lineCount * 2;
	m_vbuffer_lines[idx + 0].position = startPosition;
	m_vbuffer_lines[idx + 0].color = color;
	m_vbuffer_lines[idx + 1].position = endPosition;
	m_vbuffer_lines[idx + 1].color = color;
	m_lineCount++;
}

void DebugDrawLineBatch::draw()
{
	// shrink to fit
	if (m_vbuffer_lines.size() != m_lineCount * 2)
		m_vbuffer_lines.resize(m_lineCount * 2);

	// update resource
	m_vbuffer_lines.updateBuffer();

	// fill draw instance
	m_pipeInstance->m_vbufferResources.clear();
	m_pipeInstance->setVertexBuffer(0, m_vbuffer_lines);
	m_pipeInstance->setVertexDrawCall((UINT)m_lineCount * 2, 0);
	// Push draw instance
	Graphics::getInstance()->pushPipelineInstance(m_pipeInstance, RenderingSection::LateRendering);

	// Reset
	m_lineCount = 0;
}

size_t DebugDrawSRVs::getCapacity()
{
	return m_instances.size();
}

void DebugDrawSRVs::init()
{
	// Quad Vertex Buffer
	m_vbuffer_quad.resize(6);
	m_vbuffer_quad[0] = float4(1, 1, 1, 0);
	m_vbuffer_quad[1] = float4(1, -1, 1, 1);
	m_vbuffer_quad[2] = float4(-1, 1, 0, 0);
	m_vbuffer_quad[3] = float4(-1, -1, 0, 1);
	m_vbuffer_quad[4] = float4(-1, 1, 0, 0);
	m_vbuffer_quad[5] = float4(1, -1, 1, 1);
	m_vbuffer_quad.updateBuffer();
}

void DebugDrawSRVs::addInfrontDeferred(Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> srv, float2 topLeftUV, float2 bottomRightUV)
{
	SRVInstance* instance = nullptr;
	// get instance
	if (m_calls < m_instances.size())
	{
		// take instance reference
		instance = &m_instances[m_calls];
	}
	else
	{
		// create new instance
		m_instances.push_back(SRVInstance());
		instance = &m_instances.back();
		instance->section = RenderingSection::LateRendering;
		instance->m_cbuffer_screenCoords.init();
		instance->m_pipeInstance->setConstantBuffer(0, instance->m_cbuffer_screenCoords, PipelineStage::Stage_Vertex);
		instance->m_pipeInstance->setVertexBuffer(0, m_vbuffer_quad);
		instance->m_pipeInstance->setVertexDrawCall(6, 0);
	}
	// increment call count
	m_calls++;
	// set instance
	float4 rect = float4(topLeftUV.x, topLeftUV.y, bottomRightUV.x, bottomRightUV.y);
	instance->m_cbuffer_screenCoords.set(rect);
	instance->m_cbuffer_screenCoords.updateBuffer();
	instance->m_pipeInstance->setShaderResourceView(0, srv, PipelineStage::Stage_Fragment);
}

void DebugDrawSRVs::addBehindDeferred(Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> srv, float2 topLeftUV, float2 bottomRightUV)
{
	SRVInstance* instance = nullptr;
	// get instance
	if (m_calls < m_instances.size())
	{
		// take instance reference
		instance = &m_instances[m_calls];
	}
	else
	{
		// create new instance
		m_instances.push_back(SRVInstance());
		instance = &m_instances.back();
		instance->section = RenderingSection::BackgroundRendering;
		instance->m_cbuffer_screenCoords.init();
		instance->m_pipeInstance->setConstantBuffer(0, instance->m_cbuffer_screenCoords, PipelineStage::Stage_Vertex);
		instance->m_pipeInstance->setVertexBuffer(0, m_vbuffer_quad);
		instance->m_pipeInstance->setVertexDrawCall(6, 0);
	}
	// increment call count
	m_calls++;
	// set instance
	float4 rect = float4(topLeftUV.x, topLeftUV.y, bottomRightUV.x, bottomRightUV.y);
	instance->m_cbuffer_screenCoords.set(rect);
	instance->m_cbuffer_screenCoords.updateBuffer();
	instance->m_pipeInstance->setShaderResourceView(0, srv, PipelineStage::Stage_Fragment);
}

void DebugDrawSRVs::draw()
{
	// shrink to fit
	if (m_instances.size() != m_calls)
		m_instances.resize(m_calls);

	// push instances
	for (size_t i = 0; i < m_calls; i++)
		Graphics::getInstance()->pushPipelineInstance(m_instances[i].m_pipeInstance, m_instances[i].section);

	// Reset
	m_calls = 0;
}
