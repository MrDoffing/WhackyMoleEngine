#include "pch.h"
#include "GameObject.h"
#include "MeshRepository.h"
#include "Physics.h"

void GameObject::update(double dt)
{
}

bool GameObject::isMarkedForDeletion() const
{
	return m_markedForDeletion;
}

void GameObject::markForDeletion()
{
	m_markedForDeletion = true;
}

void GameObject::setPosition(float3 position)
{
	Transformation::setPosition(position);
	setActorPosition(position);
}

void GameObject::setRotation(float3 rotation)
{
	Transformation::setRotation(rotation);
	setActorRotation(rotation);
}

void GameObject::onDestruction()
{
}

GameObject::GameObject(ClassID classID, PhysicsType type) : Identifier(classID), PhysicsObject(type)
{
}
