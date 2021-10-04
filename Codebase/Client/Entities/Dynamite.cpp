#include "pch.h"
#include "Dynamite.h"

void Dynamite::_draw(const float4x4& matrix)
{
	m_model.draw(matrix);
}

DirectX::BoundingBox Dynamite::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void Dynamite::update(double dt)
{
}

Dynamite::Dynamite()
{
	m_model.load("sphere.fbx");
	setScale(0.1f);
	GameObject::createCollisionMesh("cube.fbx");
}
