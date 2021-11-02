#include "pch.h"
#include "ImpenetrableBox.h"
#include "Graphics.h"

void ImpenetrableBox::_draw(const float4x4& matrix)
{
	m_mesh.setPosition(getPosition());
	m_mesh.setRotation(getRotation());
	m_mesh.setScale(getScale());
	m_mesh.draw();
}

DirectX::BoundingBox ImpenetrableBox::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void ImpenetrableBox::setCollision()
{
	attachBox(getPosition(), getRotation(), getScale(), float3(0.5f));
	setMass(10.f);
}

bool ImpenetrableBox::raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal)
{
	m_mesh.setPosition(getPosition());
	m_mesh.setRotation(getRotation());
	m_mesh.setScale(getScale());
	return m_mesh.raycast(rayPosition, rayDirection, distance, intersectionPosition, intersectionNormal);
}

ImpenetrableBox::ImpenetrableBox() : GameObject(Identifier::GetClassID<ImpenetrableBox>(), PhysicsType::Static)
{
	m_mesh.load("cube.fbx");
	m_mesh.setColor(m_borderColor);
}
