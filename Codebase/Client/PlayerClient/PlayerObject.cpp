#include "pch.h"
#include "PlayerObject.h"

PlayerObject::PlayerObject(ClassID classID, PhysicsType type) :
	GameObject(classID, type)
{
	ECS_Entity::addComponent(static_cast<I_Player*>(this));
	ECS_Entity::addComponent<PlayerObject>(this);
}
