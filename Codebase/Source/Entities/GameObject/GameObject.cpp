#include "pch.h"
#include "GameObject.h"
#include "MeshRepository.h"
#include "Physics.h"
#include "ObjectRoot.h"
#include "fstreamLib.h"
#include "IdentifierInstantiator.h"

void GameObject::onInternalMessage(int type, DataStream& message)
{
}

void GameObject::onExternalMessage(int type, NetworkID networkId_sender, DataStream& message)
{
}

void GameObject::onTransformChange()
{
	// Place code here if you want to do something when the transform changes.
	// ...
	// Otherwise, forward the call to the derived class.
	_onTransformChange();
}

void GameObject::update(double dt)
{
	NetworkObjectIdentifier::collectMessages();
	_update(dt);
	for (size_t i = 0; i < ObjectNode::getChildCount(); i++)
		static_cast<GameObject*>(ObjectNode::getChildren()[i].get())->update(dt);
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
	if (Transformation::getScale() != scale) {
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
}

void GameObject::onDestruction()
{
}

void GameObject::onInitilization()
{
}

void GameObject::imgui_edit()
{
}

bool GameObject::raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal, float4x4 matrix)
{
	if (rayDirection.Length() < 0.00001f || distance < 0.00001f)
		return false;

	// Get matrices
	float4x4 mWorld = matrix;
	float4x4 mInvWorld = mWorld.Invert();
	float4x4 mInvTraWorld = mInvWorld.Transpose();
	// Transform to local space
	float3 lrayPos = float3::Transform(rayPosition, mInvWorld);
	float3 lrayPosDest = float3::Transform(rayPosition + rayDirection * distance, mInvWorld);
	float3 lrayDir = lrayPosDest - lrayPos;
	float lrayDistance = lrayDir.Length();
	lrayDir /= lrayDistance;
	// local raycast
	float3 lIntersectionPosition, lIntersectionNormal;
	if (raycast_localSpace(lrayPos, lrayDir, lrayDistance, lIntersectionPosition, lIntersectionNormal))
	{
		// position
		intersectionPosition = float3::Transform(lIntersectionPosition, mWorld);
		// normal
		intersectionNormal = float3::TransformNormal(lIntersectionNormal, mInvTraWorld);
		intersectionNormal.Normalize();
		// distance
		distance = (intersectionPosition - rayPosition).Length();
		return true; // hit
	}
	else
		return false; // miss
}

bool GameObject::raycast_objectSpace(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal)
{
	return raycast(rayPosition, rayDirection, distance, intersectionPosition, intersectionNormal, Transformation::getMatrix());
}

bool GameObject::raycast_worldSpace(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal)
{
	return raycast(rayPosition, rayDirection, distance, intersectionPosition, intersectionNormal, ObjectNode::getHierarchyMatrix());
}

void GameObject::read_sceneNode(std::ifstream& file)
{
	std::string nodeName = fileRead(file);
	ObjectNode::setNodeName(nodeName);
	Transformation::stream_read(file);
	read_sceneNode_internal(file);
	size_t size = fileRead<size_t>(file);
	for (size_t i = 0; i < size; i++) {
		// read object type
		ClassID cid = fileRead<ClassID>(file);

		// create node (of correct type)
		std::shared_ptr<ObjectNode> node = IdentifierInstantiator::Create(cid);
		ObjectNode::addChild(node);

		// read object
		GameObject* gobj = static_cast<GameObject*>(node.get());
		gobj->read_sceneNode(file);
	}
}

void GameObject::write_sceneNode(std::ofstream& file)
{
	fileWrite(file, ObjectNode::getNodeName());
	Transformation::stream_write(file);
	write_sceneNode_internal(file);
	fileWrite<size_t>(file, getChildren().size());
	for (size_t i = 0; i < getChildren().size(); i++) {
		GameObject* gobj = static_cast<GameObject*>(getChildren()[i].get());
		// write object type
		fileWrite<ClassID>(file, gobj->getClassID());
		// write object
		gobj->write_sceneNode(file);
	}
}

GameObject::GameObject(ClassID classID, PhysicsType type, bool useOctree) : Identifier(classID), PhysicsObject(type, this)
{
	m_useOctree = useOctree;
	ECS_Entity::addComponent(this);
}
