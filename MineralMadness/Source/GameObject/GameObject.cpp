#include "pch.h"
#include "GameObject.h"

void GameObject::_draw(const float4x4& matrix)
{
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
}
