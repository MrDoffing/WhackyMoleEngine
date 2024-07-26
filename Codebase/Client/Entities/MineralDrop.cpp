#include "pch.h"
#include "MineralDrop.h"
#include "Physics.h"
#include "Graphics.h"
#include "Scene.h"

MineralDrop::MineralDrop(float3 pos, float scale, int minerals) : GameObject(Identifier::GetClassID<MineralDrop>(), PhysicsType::Static)
{
	m_minerals = minerals;
	m_id = NULL;
	m_dropSource = CLIENT_ID_NULL;
	setModelName("Bag.fbx");
	setColor(float3(1000.f, 1000.f, 0.f));
	this->setPosition(pos);
	this->setScale(float3(scale, scale, scale));
	attachBox(float3(), DirectX::SimpleMath::Quaternion(), float3(0.3f, 0.3f, 0.3f), float3(0.5f, 0.5f, 0.5f));
	setMass(10.0f);

	m_sound_pickup.setSound("bagPickup");
}

MineralDrop::~MineralDrop()
{
	if (m_id != 0)
		Client::getInstance()->freeNetworkId(m_id);
}

void MineralDrop::_draw(const float4x4& matrix)
{
	m_mesh.draw(matrix);
}

DirectX::BoundingBox MineralDrop::getLocalBoundingBox() const
{
	return m_mesh.getLocalBoundingBox();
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
	m_mesh.load(name);
}

void MineralDrop::setColor(float3 color)
{
	m_mesh.setColor(color);
}

void MineralDrop::playPickupSound()
{
	m_sound_pickup.play();
}
