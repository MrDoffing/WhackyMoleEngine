#include "pch.h"
#include "MineralDrop.h"
#include "Physics.h"
#include "Graphics.h"

MineralDrop::MineralDrop(float3 pos, int minerals) : GameObject(Identifier::GetClassID<MineralDrop>(), PhysicsType::Static)
{
	m_minerals = minerals;
	m_id = NULL;
	m_dropSource = NULL;
	this->setPosition(pos);
	attachBox(float3(),float3(), float3(0.3f, 0.3f, 0.3f), float3(0.5f, 0.5f, 0.5f));
	setMass(10.0f);
}

MineralDrop::~MineralDrop()
{
}

void MineralDrop::_draw(const float4x4& matrix)
{
	Graphics::getInstance()->debugDraw_model(
		"Cube.fbx",
		this->getPosition(),
		this->getRotation(),
		float3(0.3f, 0.3f, 0.3f),
		float3(0.f, 1.f, 0.f));
}

DirectX::BoundingBox MineralDrop::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

int MineralDrop::getMinerals()
{
	return m_minerals;
}

void MineralDrop::setMinerals(int nr)
{
	m_minerals = nr;
}

void MineralDrop::addMinerals(int nr)
{
	m_minerals += nr;
}

void MineralDrop::setSource(int s)
{
	m_dropSource = s;
}

void MineralDrop::setId(int id)
{
	m_id = id;
}

int MineralDrop::getDropId()
{
	return m_id;
}
