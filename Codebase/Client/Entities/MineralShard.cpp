#include "pch.h"
#include "MineralShard.h"
#include "Graphics.h"
#include "Physics.h"

MineralShard::MineralShard() : GameObject(Identifier::GetClassID<MineralShard>(), PhysicsType::Dynamic)
{
	attachBox(float3(), float3(), float3(0.05f / 2, 0.05f / 2, 0.05f / 2), float3(0.5f, 0.5f, 0.5f));
	setMass(5.0f);

	m_modelName = "Cube.fbx";
	m_color = float3(0.f, 0.f, 1.f);
	Taggable::attachTag(Tag::Tag_Pushable);
}

MineralShard::MineralShard(float3 pos) : GameObject(Identifier::GetClassID<MineralShard>(), PhysicsType::Dynamic)
{
	attachBox(float3(), float3(), float3(0.05f / 2, 0.05f / 2, 0.05f / 2), float3(0.5f, 0.5f, 0.5f));
	setMass(5.0f);

	m_modelName = "Cube.fbx";
	this->setPosition(pos);
	this->setScale(float3(0.05f, 0.05f, 0.05f));
	m_color = float3(0.f, 0.f, 1.f);
	Taggable::attachTag(Tag::Tag_Pushable);
}

MineralShard::~MineralShard()
{
}

void MineralShard::_draw(const float4x4& matrix)
{
	Graphics::getInstance()->debugDraw_model(
		m_modelName,
		this->getPosition(),
		this->getRotation(),
		this->getScale(),
		m_color);
}

DirectX::BoundingBox MineralShard::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void MineralShard::update(double dt)
{
	Transformation::setPosition(getActorPosition());
	Transformation::setRotation(getActorRotation());
}

void MineralShard::setModel(std::string modelName)
{
	m_modelName = modelName;
}

void MineralShard::setColor(float3 color)
{
	m_color = color;
}



