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

void ImpenetrableBox::createCollisionShape(float3 scale)
{
	attachBox(float3(0.f), DirectX::SimpleMath::Quaternion(), scale * 0.5f, float3(0.5f));
}

DirectX::BoundingBox ImpenetrableBox::getLocalBoundingBox() const
{
	return DirectX::BoundingBox(float3(0.f), float3(0.5f));
}

bool ImpenetrableBox::raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal)
{
	m_mesh.setPosition(getPosition());
	m_mesh.setRotation(getRotation());
	m_mesh.setScale(getScale());
	return m_mesh.raycast(rayPosition, rayDirection, distance, intersectionPosition, intersectionNormal);
}

ImpenetrableBox::ImpenetrableBox(float3 position, float3 scale) : GameObject(Identifier::GetClassID<ImpenetrableBox>(), PhysicsType::Static)
{
	setPosition(position);
	setScale(scale);
	createCollisionShape(scale);
	m_mesh.load("cube.fbx");
	m_mesh.setColor(m_borderColor);
}
