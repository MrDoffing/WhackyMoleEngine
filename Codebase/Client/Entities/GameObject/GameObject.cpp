#include "pch.h"
#include "GameObject.h"
#include "MeshRepository.h"
#include "Physics.h"

void GameObject::_update(double dt)
{
}

Animation3D& GameObject::getAnimation()
{
	return m_animation;
}

const Animation3D& GameObject::getAnimation() const
{
	return m_animation;
}

void GameObject::update(double dt)
{
	m_animation.update(dt);
	_update(dt);
}

void GameObject::draw()
{
	if (isVisible())
		_draw(m_animation.getAnimationMatrix() * getMatrix());
}

void GameObject::draw(const float4x4& matrix)
{
	if (isVisible())
		_draw(m_animation.getAnimationMatrix() * getMatrix() * matrix);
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

void GameObject::setRotation(DirectX::SimpleMath::Quaternion rotation)
{
	Transformation::setRotation(rotation);
	setActorRotation(rotation);
}

void GameObject::setScale(float3 scale)
{
	Transformation::setScale(scale);

	float scaling = 0.0f;

	// Actors can't handle non-uniform scaling, so the dimension with
	// greatest scaling will be picked to ensure that the collision 
	// mesh encompass the entire object.
	if (scale.x > scaling)
		scaling = scale.x;
	if (scale.y > scaling)
		scaling = scale.y;
	if (scale.z > scaling)
		scaling = scale.z;

	setActorScale(scaling);
}

void GameObject::onDestruction()
{
}

GameObject::GameObject(ClassID classID, PhysicsType type) : Identifier(classID), PhysicsObject(type, this)
{
}
