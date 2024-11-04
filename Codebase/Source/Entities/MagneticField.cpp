#include "pch.h"
#include "MagneticField.h"
#include "Graphics.h"
#include "MeshRepository.h"

 // checkout DebugDrawModelBatch for ideas

size_t DebugDrawMagneticField::getCapacity() const
{
	return m_vbuffer_instancing.size();
}

std::string DebugDrawMagneticField::getMeshName() const
{
	return m_name;
}

bool DebugDrawMagneticField::load(std::string fbxName)
{
	m_meshResource = MeshRepository::getInstance()->get(fbxName, true);
	m_name = fbxName;

	return true;
}

void DebugDrawMagneticField::add(float3 position, DirectX::SimpleMath::Quaternion rotation, float3 scale, float3 color)
{
	Transformation transformation;
	transformation.setPosition(position);
	transformation.setRotation(rotation);
	transformation.setScale(scale);
	add(transformation.getMatrix(), color);
}

void DebugDrawMagneticField::add(const float4x4& worldMatrix, float3 color)
{
	InstanceBuffer* instanceBuffer = nullptr;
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
	instanceBuffer->color = color;
}

void DebugDrawMagneticField::draw()
{
	if (!m_meshResource.isLoaded())
		return;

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
	// reset calls
	drawCalls = 0;
}

bool DebugDrawMagneticField::operator==(const std::string& str) const
{
	return m_name == str;
}