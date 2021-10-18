#include "pch.h"
#include "MineralShard.h"

void MineralShard::_draw(const float4x4& matrix)
{
}

DirectX::BoundingBox MineralShard::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

MineralShard::MineralShard() : GameObject(Identifier::GetClassID<MineralShard>())
{
	Taggable::attachTag(Tag::Tag_Pushable);
}
