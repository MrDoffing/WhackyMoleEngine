#include "pch.h"
#include "MineralDrop.h"
#include "Physics.h"
#include "Graphics.h"
#include "Scene.h"

MineralDrop::MineralDrop(float3 pos, float scale, int minerals) : GameObject(Identifier::GetClassID<MineralDrop>(), PhysicsType::Static)
{
	m_minerals = minerals;
	m_id = NULL;
	m_dropSource = 0;
	m_modelName = "Bag.fbx";
	m_color = float3(1000.f,1000.f,0.f);
	this->setPosition(pos);
	this->setScale(float3(scale, scale, scale));
	attachBox(float3(), DirectX::SimpleMath::Quaternion(), float3(0.3f, 0.3f, 0.3f), float3(0.5f, 0.5f, 0.5f));
	setMass(10.0f);
}

MineralDrop::~MineralDrop()
{
	if (m_id != 0)
		Client::getInstance()->freeNetworkId(m_id);
}

void MineralDrop::_draw(const float4x4& matrix)
{
	Graphics::getInstance()->debugDraw_model(
		m_modelName,
		this->getPosition(),
		this->getRotation(),
		this->getScale(),
		m_color);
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

void MineralDrop::setSource(ClientID s)
{
	m_dropSource = s;
}

void MineralDrop::setId(NetworkID id)
{
	m_id = id;
}

NetworkID MineralDrop::getDropId()
{
	return m_id;
}

void MineralDrop::setModelName(std::string name)
{
	m_modelName = name;
}

void MineralDrop::setColor(float3 color)
{
	m_color = color;
}

void MineralDrop::playPickupSound()
{
	AudioController::getInstance()->quickPlay("mineral_pickup", 0.814000f, 0.845000f);
	AudioController::getInstance()->quickPlay("mineral_pickup", 0.474000f, 0.948000f);
	AudioController::getInstance()->quickPlay("mineral_pickup", 0.711000f, 0.565000f);
}
