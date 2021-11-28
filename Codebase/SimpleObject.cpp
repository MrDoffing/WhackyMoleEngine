#include "pch.h"
#include "SimpleObject.h"

void SimpleObject::_draw(const float4x4& matrix)
{
	m_mesh.draw(matrix);
}

void SimpleObject::_update(double dt)
{
}

DirectX::BoundingBox SimpleObject::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

bool SimpleObject::load(std::string fbx)
{
	return m_mesh.load(fbx);
}

SimpleObject::SimpleObject() : GameObject(Identifier::GetClassID<SimpleObject>(), PhysicsType::Static)
{
}
