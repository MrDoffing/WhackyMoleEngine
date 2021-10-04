#include "pch.h"
#include "DebugDraw.h"
#include "Graphics.h"
#include "MeshRepository.h"

void DebugModelInstance::_draw(const float4x4& matrix)
{
	m_cbuffer_color.updateBuffer();
	Graphics::getInstance()->pushPipelineInstance_Opaque(m_pipeInstance);
}

DebugModelInstance::DebugModelInstance()
{
	m_cbuffer_color.init();
	m_pipeInstance = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_Model);
	m_pipeInstance->setConstantBuffer(0, getMatrixBuffer(), PipelineStage::Stage_Vertex);
	m_pipeInstance->setConstantBuffer(0, m_cbuffer_color, PipelineStage::Stage_Fragment);
}

bool DebugDrawModelBatch::load(std::string fbxName)
{
	std::shared_ptr<MeshResource> meshResource = MeshRepository::getInstance()->get(fbxName);
	if (meshResource.get() == nullptr)
		return false; // failed to find mesh

	name = fbxName;
	mesh = meshResource->mesh;

	return true;
}

void DebugDrawModelBatch::add(float3 position, float3 rotation, float3 scale, float3 color)
{
	std::shared_ptr<DebugModelInstance> instance;
	// get instance
	if (drawCalls < instances.size()) 
	{
		instance = instances[drawCalls];
	}
	else 
	{
		// create new instance
		instances.push_back(std::make_shared<DebugModelInstance>());
		instance = instances.back();
		mesh->fillPipelineInstance(*instance->m_pipeInstance.get());
	}
	// increment call count
	drawCalls++;
	// set instance
	instance->setPosition(position);
	instance->setRotation(rotation);
	instance->setScale(scale);
	float4 col(color.x, color.y, color.z, 1);
	instance->m_cbuffer_color.set(col);
}

void DebugDrawModelBatch::draw()
{
	// fit to size
	if (instances.size() != drawCalls)
		instances.resize(drawCalls);
	// draw
	for (size_t iInstance = 0; iInstance < instances.size(); iInstance++)
		instances[iInstance]->draw();
	// reset calls
	drawCalls = 0;
}

bool DebugDrawModelBatch::operator==(const std::string& str) const
{
	return name == str;
}

void DebugDrawLineBatch::add(float3 startPosition, float3 endPosition, float3 color)
{
	// check capacity and increase if necessary
	size_t capacity = m_cbuffer_lines.size() / 2;
	if (m_lineCount >= capacity)
		m_cbuffer_lines.resize((capacity + 1) * 2);
	// set instance
	size_t idx = m_lineCount * 2;
	m_cbuffer_lines[idx + 0].position = startPosition;
	m_cbuffer_lines[idx + 0].color = color;
	m_cbuffer_lines[idx + 1].position = endPosition;
	m_cbuffer_lines[idx + 1].color = color;
	m_lineCount++;
}

void DebugDrawLineBatch::draw()
{
	m_cbuffer_lines.updateBuffer();

	m_pipeInstance->m_vbufferResources.clear();
	m_pipeInstance->setVertexBuffer(0, m_cbuffer_lines);
	m_pipeInstance->setVertexDrawCall((UINT)m_lineCount * 2, 0);
	Graphics::getInstance()->pushPipelineInstance_PostDeferred(m_pipeInstance);

	m_lineCount = 0; // reset
}
