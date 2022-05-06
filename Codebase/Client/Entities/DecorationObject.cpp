#include "pch.h"
#include "Graphics.h"
#include "DecorationObject.h"
#include "MeshRepository.h"
#include "DrawableMesh.h"
#include "AudioController.h"
#include "Client.h"

void DecorationObject::_draw(const float4x4& matrix)
{
	if (!Graphics::getInstance()->debugDraw_model(m_modelName, getPosition() + m_shake,
		getRotation(), getScale(), float3(1.f)))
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

bool DecorationObject::raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal)
{
	DrawableMesh dm;
	dm.load(m_modelName);
	dm.setPosition(getPosition());
	dm.setRotation(getRotation());
	dm.setScale(getScale());

	return dm.raycast(rayPosition, rayDirection, distance, intersectionPosition, intersectionNormal);
}

void DecorationObject::takeDamage(bool byBomb, bool networkDamage)
{
	// if already damaged
	if (m_shakeDuration > 0)	
		return;

	if (!networkDamage)
	{
		// send damage package
		Client::getInstance()->m_tcpPacket << ClientToServer::packageType::DamageDecor;
		NetworkDecor packet;
		packet.networkId = m_networkId;
		packet.byBomb = byBomb;
		Client::getInstance()->m_tcpPacket << m_networkId;
	}

	// start shake animation
	shake();

	//play sound
	float pitch = RandomFloat(1.5f, 3.f);
	float volume = RandomFloat(0.8f, 1.2f);
	if (byBomb)	// so blowing up a bunch of object doesn't overpower the explosion sound
		volume *= 0.2f;
	AudioController::getInstance()->quickPlay3D("rock_hit", getPosition(), volume, pitch);

	// spew some particles. idea: try to sample random points of the mesh for materials
}

void DecorationObject::shake()
{
	m_shakeIntensity = 0.10f;
	m_shakeDuration = 0.15f;
	m_shakeFade = m_shakeDuration * 0.9f;

}

void DecorationObject::update(double dt)
{
	// update shake
	if (m_shakeDuration > 0)
	{
		m_shake.x = cos((0.3f - m_shakeDuration) * 100) * m_shakeFade * m_shakeIntensity;
		m_shake.y = sin((0.3f - m_shakeDuration) * 100) * m_shakeFade * m_shakeIntensity;

		m_shakeDuration -= (float)dt;
		m_shakeFade = m_shakeDuration * 0.9f;

		if (m_shakeDuration <= 0)
			markForDeletion();
	}
}
