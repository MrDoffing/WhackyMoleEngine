#include "pch.h"
#include "GameObject.h"
#include <Graphics.h>
#include "MeshRepository.h"

void GameObject::createPipelineInstance()
{
	if (m_mesh.get() != nullptr) 
	{
		m_pipelineInstance = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_Model);
		m_pipelineInstance->setConstantBuffer(0, getMatrixBuffer(), PipelineStage::Stage_Vertex);
		m_mesh->fillPipelineInstance(*m_pipelineInstance.get());
	}
}

void GameObject::_draw(const float4x4& matrix)
{
	// refill pipeline instance incase if mesh has been reloaded
	m_mesh->fillPipelineInstance(*m_pipelineInstance.get());
	// push pipeline instance
	Graphics::getInstance()->pushPipelineInstance_Opaque(m_pipelineInstance);
}

void GameObject::_drawShadow(const float4x4& matrix)
{
}

DirectX::BoundingBox GameObject::getLocalBoundingBox() const
{
	DirectX::BoundingBox bb;
	DirectX::BoundingBox::CreateFromPoints(bb, getPosition(), getPosition()); // Point with no extensions
	return bb;
}

void GameObject::load(std::string fbxName)
{
	m_mesh = MeshRepository::getInstance()->get(fbxName)->mesh;
	createPipelineInstance();
}

void GameObject::update(double dt)
{
}

void GameObject::updatePhysics(double dt)
{
}

void GameObject::onDestruction()
{
}

GameObject::GameObject()
{
}
