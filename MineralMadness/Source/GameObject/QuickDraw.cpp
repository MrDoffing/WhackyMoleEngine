#include "pch.h"
#include "QuickDraw.h"
#include "Graphics.h"
#include "MeshRepository.h"

void QuickInstance::_draw(const float4x4& matrix)
{
	m_cbuffer_color.updateBuffer();
	Graphics::getInstance()->pushPipelineInstance_Opaque(m_pipeInstance);
}

QuickInstance::QuickInstance()
{
	m_cbuffer_color.init();
	m_pipeInstance = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_Model);
	m_pipeInstance->setConstantBuffer(0, getMatrixBuffer(), PipelineStage::Stage_Vertex);
	m_pipeInstance->setConstantBuffer(0, m_cbuffer_color, PipelineStage::Stage_Fragment);
}

bool QuickDrawBatch::load(std::string fbxName)
{
	std::shared_ptr<MeshResource> meshResource = MeshRepository::getInstance()->get(fbxName);
	if (meshResource.get() == nullptr)
		return false; // failed to find mesh

	name = fbxName;
	mesh = meshResource->mesh;

	return true;
}

void QuickDrawBatch::add(float3 position, float3 rotation, float3 scale, float3 color)
{
	std::shared_ptr<QuickInstance> instance;
	if (drawCalls < instances.size()) 
	{
		instance = instances[drawCalls];
	}
	else 
	{
		instances.push_back(std::make_shared<QuickInstance>());
		instance = instances.back();
		mesh->fillPipelineInstance(*instance->m_pipeInstance.get());
	}
	drawCalls++;
	// set instance
	instance->setPosition(position);
	instance->setRotation(rotation);
	instance->setScale(scale);
	float4 col(color.x, color.y, color.z, 1);
	instance->m_cbuffer_color.set(col);
}

void QuickDrawBatch::draw()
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

bool QuickDrawBatch::operator==(const std::string& str) const
{
	return name == str;
}
