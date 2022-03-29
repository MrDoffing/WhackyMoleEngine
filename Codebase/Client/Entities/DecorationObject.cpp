#include "pch.h"
#include "Graphics.h"
#include "DecorationObject.h"
#include "MeshRepository.h"

void DecorationObject::_draw(const float4x4& matrix)
{
	if (!Graphics::getInstance()->debugDraw_model(m_modelName, matrix, float3(1.f)))
	{
		setScale(float3(2.f));
		m_modelName = "cube.fbx"; // repeatedly trying to draw wrong model killed fps
	}

}
DecorationObject::DecorationObject() : GameObject(Identifier::GetClassID<DecorationObject>(), PhysicsType::Static)
{
	Taggable::attachTag(Tag::Tag_Hitable);
}

DecorationObject::~DecorationObject()
{
}

int DecorationObject::getNetworkId() const
{
	return m_networkId;
}

void DecorationObject::setNetworkId(int id)
{
	m_networkId = id;
}

std::string DecorationObject::getModelName() const
{
	return m_modelName;
}

void DecorationObject::setModelName(std::string name)
{
	m_modelName = name;
}

DirectX::BoundingBox DecorationObject::getLocalBoundingBox() const
{	
	std::shared_ptr<MeshResource> meshResource = MeshRepository::getInstance()->get(m_modelName);
	return meshResource->mesh->getLocalBoundingBox();
}
