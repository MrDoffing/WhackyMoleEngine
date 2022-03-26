#include "pch.h"
#include "Graphics.h"
#include "DecorationObject.h"

void DecorationObject::_draw(const float4x4& matrix)
{
	Graphics::getInstance()->debugDraw_model(m_modelName, matrix, float3(1.f));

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
