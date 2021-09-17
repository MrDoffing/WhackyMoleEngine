#include "pch.h"
#include "GameObject.h"
#include <Graphics.h>

void GameObject::_draw(const float4x4& matrix)
{
	// temp work
	// m_mesh->getPipelineInstance(0).
	std::shared_ptr<PipelineInstance> sp = m_mesh->getPipelineInstance(0);
	Graphics::getInstance()->pushPipelineInstance_Opaque(sp);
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
	// temp
	FbxLoader fb;	
	m_mesh = std::make_shared<XMMesh>();
	fb.loadFbx(m_mesh, "FirstObject", "Resources/Models/Dumbell.fbx");
	m_mesh->fillPipelineInstances();
}
