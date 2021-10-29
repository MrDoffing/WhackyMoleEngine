#include "pch.h"
#include "Mineral.h"
#include "Graphics.h"
#include "Physics.h"
#include "MineralShard.h"
#include "Scene.h"

Mineral::Mineral() : GameObject(Identifier::GetClassID<Mineral>(), PhysicsType::Static)
{
	m_health = 30;
	m_modelName = "Mineral1.fbx";
	m_mesh.load(m_modelName);
	m_color = float3(1.f, 1.f, 1.f);
	Taggable::attachTag(Tag::Tag_Hitable);
}

Mineral::~Mineral()
{
}

void Mineral::_draw(const float4x4& matrix)
{
	m_mesh.setPosition(this->getPosition() + m_shake);
	m_mesh.setRotation(this->getRotation());
	m_mesh.draw();
}

DirectX::BoundingBox Mineral::getLocalBoundingBox() const
{
	return m_mesh.getLocalBoundingBox();
}

void Mineral::update(double dt)
{
	if (m_shakeDuration > 0)
	{
		m_shake.x = cos(m_shakeDuration * 100) * m_shakeFade * m_shakeIntensity;
		m_shake.y = sin(m_shakeDuration * 100) * m_shakeFade * m_shakeIntensity;

		m_shakeDuration -= (float)dt;
		m_shakeFade = m_shakeDuration * 0.9f;
	}
}

// Temporary function to set hitbox to correct place untile Euler to Quaternian convertion is fixed.
// If Mineral rotation or position is changed after hitbox is created it will most likly be wrong.
void Mineral::setHitbox()
{
	float3 position = getPosition();
	float3 up = this->getForward(); //It should be up but is acutally forward because blender :')
	position += (up * 0.10f);

	attachSphere(float3(), float3(), 0.14f, float3(0.5f, 0.5f, 0.5f));
	setActorPosition(position);
}

void Mineral::setModel(std::string modelName)
{
	m_modelName = modelName;
	m_mesh.load(m_modelName);
}

void Mineral::setColor(float3 color)
{
	m_color = color;
	m_mesh.setColor(m_color);
}

void Mineral::initLight()
{
	m_light.setPosition(getPosition() + getForward() * 0.28f);
	m_light.setRadius(RandomFloat(2, 4));
	float3 color = getColor();
	m_light.setDiffuseColor(color);
	m_light.setSpecularColor(color * 0.5f);
}

PointLight& Mineral::getLight()
{
	return m_light;
}

float3 Mineral::getColor() const
{
	return m_color;
}

void Mineral::setNetworkId(int id)
{
	m_networkId = id;
}

int Mineral::getNetworkId() const
{
	return m_networkId;
}

void Mineral::takeDamage(int damage, bool networkDamage)
{
	m_health -= damage;
	shake();
	this->setColor(m_color * float(m_health) / 30.0f);

	if (!networkDamage)
		Client::getInstance()->dealDamageToMineral(m_networkId, damage);

	if (m_health <= 0)
		this->markForDeletion();

	if (m_health < 10)
		m_mineralSound = AudioController::getInstance()->play("mineral_hit_3");
	else if (m_health < 20)
		m_mineralSound = AudioController::getInstance()->play("mineral_hit_2");
	else
		m_mineralSound = AudioController::getInstance()->play("mineral_hit_1");

	float distance = DirectX::SimpleMath::Vector3::Distance(getScene()->m_player.getPosition(), getPosition());
	AudioController::getInstance()->scaleVolumeByDistance(m_mineralSound, distance, 1.0f, 20.f);
}

int Mineral::getHealth()
{
	return m_health;
}

void Mineral::spawnShard()
{
	Scene* scene = SceneItem::getScene();
	std::shared_ptr<MineralShard> temp = scene->createGameObject<MineralShard>();
	temp->setPosition(this->getPosition() + float3(0.f, 0.5f, 0.f));
	temp->setScale(float3(0.05f));
}

bool Mineral::mineralRaycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal)
{
	return m_mesh.raycast(rayPosition,  rayDirection, distance,  intersectionPosition, intersectionNormal);
}

void Mineral::shake()
{
	m_shakeIntensity = 0.15f;
	m_shakeDuration = 0.2f;
	m_shakeFade = 1;
}

