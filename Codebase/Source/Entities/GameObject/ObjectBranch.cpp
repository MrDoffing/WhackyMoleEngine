#include "pch.h"
#include "ObjectBranch.h"

void ObjectBranch::_draw(const float4x4& matrix)
{
}

DirectX::BoundingBox ObjectBranch::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void ObjectBranch::imgui_edit()
{
	ObjectNode::imgui_properties();
}

ObjectBranch::ObjectBranch() : GameObject(Identifier::GetClassID<ObjectBranch>(), PhysicsType::Static)
{
	ObjectNode::setNodeName("Branch");
}
