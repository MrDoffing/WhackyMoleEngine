#include "pch.h"
#include "Graphics.h"
#include "DecorationObject.h"
#include "MeshRepository.h"
#include "DrawableMesh.h"
#include "AudioController.h"
#include "Network.h"
#include "Scene.h"

void DecorationObject::_draw(const float4x4& matrix)
{
	float4x4 mat = matrix;
	mat = mat * float4x4::CreateTranslation(m_shake);
	m_mesh.draw(mat);
}
void DecorationObject::spawnParticlesHit()
{
	// get information from model
	VertexBuffer<Mesh::Material> materials = m_mesh.getMesh()->getMaterialVertexBuffer();
	// grab some random colors
	std::vector<float3> colors;
	int nrColors = 10;
	for (int i = 0; i < nrColors; ++i)
	{
		int r = rand() % materials.size();
		float4 color4 = materials[r].color;
		colors.push_back(float3(color4.x, color4.y, color4.z));
	}

	// spawn particles
	std::shared_ptr<ParticleSystem> destructionParticles = getScene()->createGameObject<ParticleSystem>();
	destructionParticles->loadPreset("modelHit");
	std::shared_ptr<ParticleCache> cache = destructionParticles->getCache("Cache");
	if (cache.get()) {
		cache->getDescription().colors = colors;
		cache->getDescription().meshShape.load(m_mesh.getMeshName());
		cache->getDescription().orbitOrigin = getScene()->getPlayer().getPosition();
	}

	destructionParticles->setPosition(getPosition());
	destructionParticles->setRotation(getRotation());
	destructionParticles->setScale(getScale());
	destructionParticles->burst();
	destructionParticles->markForDeletion(); // remove when done

}
void DecorationObject::spawnParticlesDestruction()
{
	// get information from model
	VertexBuffer<Mesh::Material> materials = m_mesh.getMesh()->getMaterialVertexBuffer();
	// grab some random colors
	std::vector<float3> colors;
	int nrColors = 10;
	for (int i = 0; i < nrColors; ++i)
	{
		int r = rand() % materials.size();
		float4 color4 = materials[r].color;
		colors.push_back(float3(color4.x, color4.y, color4.z));
	}

	// spawn particles
	std::shared_ptr<ParticleSystem> destructionParticles = getScene()->createGameObject<ParticleSystem>();
	destructionParticles->loadPreset("modeldestruction");
	std::shared_ptr<ParticleCache> cache = destructionParticles->getCache("Cache0");
	if (cache.get()) {
		cache->getDescription().colors = colors;
		cache->getDescription().meshShape.load(m_mesh.getMeshName());
		cache->getDescription().orbitOrigin = getScene()->getPlayer().getPosition();
	}
	cache = destructionParticles->getCache("Cache1");
	if (cache.get()) {
		cache->getDescription().colors = colors;
		cache->getDescription().meshShape.load(m_mesh.getMeshName());
		cache->getDescription().orbitOrigin = getScene()->getPlayer().getPosition();
	}
	destructionParticles->setPosition(getPosition());
	destructionParticles->setRotation(getRotation());
	destructionParticles->setScale(getScale());
	destructionParticles->burst();
	destructionParticles->markForDeletion(); // remove when done

}

DecorationObject::DecorationObject() : GameObject(Identifier::GetClassID<DecorationObject>(), PhysicsType::None)
{
	m_destructionSound.setSound("decorationDestruction");

	Taggable::attachTag(Tag::Tag_Hitable);
}

DecorationObject::~DecorationObject()
{
}

std::string DecorationObject::getModelName() const
{
	return m_mesh.getMeshName();
}

void DecorationObject::setModelName(std::string name)
{
	if (!m_mesh.load(name))
	{
		m_mesh.load("cube.fbx");
	}
}

void DecorationObject::setDestructionSoundName(std::string name)
{
	m_destructionSound.setSound(name);
}

void DecorationObject::onInternalMessage(int type, DataStream& message)
{
	Message msgType = (Message)type;
	switch (msgType)
	{
	case Message::Init: {
		InitParams params;
		message >> params;
		init(params);
	} break;
	case Message::TakeDamage: {
		bool byBomb;
		message >> byBomb;
		takeDamage(byBomb, true);
	} break;
	default:
		break;
	}
}

DirectX::BoundingBox DecorationObject::getLocalBoundingBox() const
{
	return m_mesh.getLocalBoundingBox();
}

const std::vector<float3> DecorationObject::s_decorationColors = {
	// Purple
	GamePalette::Mineral::Purple::Top.getRGB(),
	// Pink
	GamePalette::Mineral::Pink::Top.getRGB(),
	// Red
	GamePalette::Mineral::Red::Top.getRGB(),
	// Orange
	GamePalette::Mineral::Orange::Top.getRGB(),
	// Yellow
	GamePalette::Mineral::Yellow::Top.getRGB(),
	// Green
	GamePalette::Mineral::Green::Top.getRGB(),
	// Cyan
	GamePalette::Mineral::Cyan::Top.getRGB(),
	// Blue
	GamePalette::Mineral::Blue::Top.getRGB(),
};

bool DecorationObject::raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal)
{
	return m_mesh.raycast(rayPosition, rayDirection, distance, intersectionPosition, intersectionNormal, getMatrix());
}

void DecorationObject::takeDamage(bool byBomb, bool networkDamage)
{
	// if already damaged
	if (m_shakeDuration > 0)
		return;

	if (!networkDamage)
	{
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)Message::TakeDamage, NetworkMessageDestination::Others);
		msg << byBomb;
		msg.send();
	}

	// start shake animation
	shake();

	//play sound
	//float pitch = RandomFloat(1.5f, 3.f);
	//float volume = RandomFloat(0.8f, 1.2f);
	//if (byBomb)	// so blowing up a bunch of object doesn't overpower the explosion sound
	//	volume *= 0.2f;
	m_destructionSound.setPosition(getPosition());
	m_destructionSound.play();

	// spew some particles. idea: try to sample random points of the mesh for materials
	spawnParticlesHit();
}

void DecorationObject::init(const InitParams& params)
{
	setPosition(params.transform.getPosition());
	setRotation(params.transform.getRotation());
	setScale(params.transform.getScale());
	setModelName(params.modelName);
	setDestructionSoundName(params.soundEntityName);

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)Message::Init, NetworkMessageDestination::Clients);
		msg << params;
		msg.send();
	}
}

void DecorationObject::shake()
{
	m_shakeIntensity = 0.10f;
	m_shakeDuration = 0.15f;
	m_shakeFade = m_shakeDuration * 0.9f;
}

void DecorationObject::_update(double dt)
{
	// update shake
	if (m_shakeDuration > 0)
	{
		m_shake.x = cos((0.3f - m_shakeDuration) * 100) * m_shakeFade * m_shakeIntensity;
		m_shake.y = sin((0.3f - m_shakeDuration) * 100) * m_shakeFade * m_shakeIntensity;

		m_shakeDuration -= (float)dt;
		m_shakeFade = m_shakeDuration * 0.9f;

		if (m_shakeDuration <= 0)
		{
			spawnParticlesDestruction();
			if (isHost())
				markForDeletion();
		}
	}
}
