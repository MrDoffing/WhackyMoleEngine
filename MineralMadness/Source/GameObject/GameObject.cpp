#include "pch.h"
#include "GameObject.h"

void GameObject::_draw(const float4x4& matrix)
{
}

void GameObject::_drawShadow(const float4x4& matrix)
{
}

BoundingBox GameObject::getLocalBoundingBox() const
{
	BoundingBox bb;
	BoundingBox::CreateFromPoints(bb, getPosition(), getPosition()); // Point with no extensions
	return bb;
}

void GameObject::update(double dt)
{
}

void GameObject::updatePhysics(double dt) {}

void GameObject::onDestruction()
{
}

GameObject::GameObject()
{
}
