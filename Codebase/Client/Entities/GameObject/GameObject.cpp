#include "pch.h"
#include "GameObject.h"
#include "MeshRepository.h"
#include "Physics.h"

bool GameObject::createCollisionMesh(std::shared_ptr<Mesh> mesh)
{
	Physics::get()->generateTriangleMeshCollider(mesh->getVertexPositions(), this->getPosition(), this->getScale());
	return true;
}

bool GameObject::createCollisionMesh(std::string fbxName)
{
	std::shared_ptr<MeshResource> meshResource = MeshRepository::getInstance()->get(fbxName);
	if (meshResource.get() == nullptr)
		return false;
	std::shared_ptr<Mesh> mesh = meshResource->mesh;
	createCollisionMesh(mesh);
	return true;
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
