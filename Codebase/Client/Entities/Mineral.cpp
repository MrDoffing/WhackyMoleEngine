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
	//this->setPosition(float3(0.f, 0.f, 0.f));
	//this->setRotation(float3(0.f, 0.f, 0.f));
	m_color = float3(1.f, 1.f, 1.f);
	Taggable::attachTag(Tag::Tag_Hitable);
}

Mineral::~Mineral()
{
	physx::PxScene* scene = Physics::get()->getScene();
	if (scene != nullptr && m_actor != nullptr)
		Physics::get()->removeActor(m_actor);
}

void Mineral::_draw(const float4x4& matrix)
{
	
	/*Graphics::getInstance()->debugDraw_model(
		m_modelName,
		this->getPosition() + m_shake,
		this->getRotation(),
		this->getScale(),
		m_color);*/
	m_mesh.setPosition(this->getPosition());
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

void Mineral::initActor()
{
	float3 position = getPosition();
	float3 up = this->getForward(); //It should be up but is acutally forward because blender :')
	position += (up * 0.10f);
	physx::PxVec3 pos(position.x, position.y, position.z);

	m_actor = Physics::get()->getPhysicsBase()->createRigidStatic(physx::PxTransform(pos));
	physx::PxShape* sphereCollisionShape = Physics::get()->createSphere(0.14f, float3(0.5f, 0.5f, 0.5f));
	//If anyone want to try get rotation of capsule correct, be my guest ;)
	/*float3 rotation = getRotation();
	float4 quat = ToQuaternion(rotation);
	physx::PxQuat pxquat(quat.x, quat.y, quat.z, quat.w);*/
	//physx::PxShape* capsuleCollisionShape = Physics::get()->createCapsule(0.07f, 0.014f, float3(0.5f, 0.5f, 0.5f));
	//capsuleCollisionShape->setLocalPose(physx::PxTransform(physx::PxVec3(0.f, 0.f, 0.f), pxquat));

	m_actor->attachShape(*sphereCollisionShape);
	m_actor->setName("mineral");
	m_actor->userData = this;
	Physics::get()->addActor(m_actor);
	sphereCollisionShape->release();
	//capsuleCollisionShape->release();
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

	if (!networkDamage)
		Client::getInstance()->dealDamageToMineral(m_networkId, damage);

	if (m_health <= 0)
		this->markForDeletion();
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
	temp->initActor();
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

