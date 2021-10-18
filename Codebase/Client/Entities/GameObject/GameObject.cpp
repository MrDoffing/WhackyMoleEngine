#include "pch.h"
#include "GameObject.h"
#include "MeshRepository.h"

bool GameObject::createCollisionMesh(std::shared_ptr<Mesh> mesh)
{
	// todo: create collision mesh
	return false;
}

bool GameObject::createCollisionMesh(std::string fbxName)
{
	std::shared_ptr<MeshResource> meshResource = MeshRepository::getInstance()->get(fbxName);
	if (meshResource.get() == nullptr)
		return false;
	std::shared_ptr<Mesh> mesh = meshResource->mesh;
	createCollisionMesh(mesh);
	return false;
}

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

void GameObject::onDestruction()
{
}

GameObject::GameObject(ClassID classID) : Identifier(classID)
{
	
}
