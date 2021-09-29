#include "pch.h"
#include "GameObject.h"
#include <Graphics.h>
#include "MeshRepository.h"

void GameObject::createPipelineInstance()
{
	if (m_mesh.get() != nullptr)
	{
		m_cbuffer_color.init();
		m_pipelineInstance = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_Model);
		m_pipelineInstance->setConstantBuffer(0, getMatrixBuffer(), PipelineStage::Stage_Vertex);
		m_pipelineInstance->setConstantBuffer(0, m_cbuffer_color, PipelineStage::Stage_Fragment);
		m_mesh->fillPipelineInstance(*m_pipelineInstance.get());
	}
}

void GameObject::_draw(const float4x4& matrix)
{
	m_cbuffer_color.updateBuffer();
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

void GameObject::setColor(float3 color)
{
	m_cbuffer_color.set(float4(color.x, color.y, color.z, 1));
}

float3 GameObject::getColor() const
{
	float4 col = m_cbuffer_color;
	return float3(col.x, col.y, col.z);
}

bool GameObject::load(std::string fbxName)
{
	std::shared_ptr<MeshResource> meshResource = MeshRepository::getInstance()->get(fbxName);
	if (meshResource.get() == nullptr)
		return false;
	m_mesh = meshResource->mesh;
	createPipelineInstance();
	return true;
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
	m_cbuffer_color.set(float4(1, 1, 1, 1));
}
