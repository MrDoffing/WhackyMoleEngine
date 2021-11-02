#include "pch.h"
#include "MineralShard.h"
#include "Graphics.h"
#include "Physics.h"
#include "Scene.h"
#include "AudioController.h"

MineralShard::MineralShard(float3 pos) : GameObject(Identifier::GetClassID<MineralShard>(), PhysicsType::Dynamic)
{
	//attachBox(float3(), float3(), float3(0.05f / 2, 0.05f / 2, 0.05f / 2), float3(0.5f, 0.5f, 0.5f));
	//setMass(5.0f);

	this->setPosition(pos);
	this->setScale(float3(0.1f));
	Taggable::attachTag(Tag::Tag_Pushable);
}

MineralShard::~MineralShard()
{
	if (m_sparkle.get()) {
		m_sparkle->setEmitingState(false);
		m_sparkle->markForDeletion();
	}
}

void MineralShard::_draw(const float4x4& matrix)
{
	//m_mesh.setPosition(getPosition());
	//m_mesh.setRotation(getRotation());
	//m_mesh.setScale(getScale());
	m_mesh.draw(matrix);

	m_light.setRadius(Map(cos((m_lightTimer + m_lightTimerOffset) * DirectX::XM_2PI * m_lightWavesPerSec), -1, 1, m_lightRadiusRange.x, m_lightRadiusRange.y));
	m_light.setPosition(getPosition() + float3(0, 0.1f, 0));
	m_light.draw();
}

DirectX::BoundingBox MineralShard::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void MineralShard::update(double dt)
{
	//Transformation::setPosition(getActorPosition());
	//Transformation::setRotation(getActorRotation());

	Scene* scene = getScene();
	if (scene == nullptr)
		return;

	if (m_sparkle.get()) {
		m_sparkle->setPosition(getPosition());
		m_sparkle->setRotation(getRotation());
		m_sparkle->setScale(getScale());
	}

	m_lightTimer += (float)dt;

	// update velocity

	// pull to player
	const float pullDistance = 2.f;
	const float grabDistance = 0.5f;
	float3 toPlayer = scene->m_player.getPosition() - getPosition();
	float distanceToPlayer = toPlayer.Length();
	toPlayer.Normalize();
	if (distanceToPlayer < pullDistance) // pull towards target
	{
		if (distanceToPlayer < grabDistance)
		{
			AudioController::getInstance()->play("mineral_pickup");
			markForDeletion();
		}
		else
			m_velocity += toPlayer * (float)dt * 10.f;
	}
	else // gravity
		m_velocity += float3(0, -1, 0) * m_gravity * (float)dt;

	m_dtAccumulation += dt;
	if ((m_velocity * (float)m_dtAccumulation).Length() > 0.001f) {
		// collision
		float3 rayDir = m_velocity * (float)m_dtAccumulation;
		float rayDistance = rayDir.Length();
		rayDir.Normalize();
		float3 rayPos = getPosition();
		int tests = 10;
		float3 intersectionPoint, intersectionNormal;
		while (scene->m_mc.shortRaycast(rayPos, rayDir, rayDistance, intersectionPoint, intersectionNormal))
		{
			float3 dir = m_velocity;
			dir.Normalize();
			float d = intersectionNormal.Dot(-dir);

			float u = 0.1f;
			float3 gravityDir(0, -1, 0);
			float frictionForce = max(intersectionPoint.Dot(-gravityDir), 0) * m_gravity * u;
			float3 bounce = m_velocity.Dot(intersectionNormal) * intersectionNormal;
			float3 horVel = m_velocity - bounce;
			m_velocity -= bounce;
			float3 horDir = horVel;
			horDir.Normalize();
			if (horVel.Length() < frictionForce * dt)
				horVel *= 0;
			else
				horVel += -horDir * frictionForce * dt;

			m_velocity = horVel + bounce * d * 0.f + intersectionNormal * 0.01f;

			// bounce
			//m_velocity = float3::Reflect(m_velocity, intersectionNormal) * m_bounceReflection;

			// slide
			//float3 bounce = m_velocity.Dot(intersectionNormal) * intersectionNormal;
			//m_velocity -= bounce * (1.f + d * 0.5f);

			rayDir = m_velocity * (float)m_dtAccumulation;
			rayDistance = rayDir.Length();
			rayDir.Normalize();

			if (tests == 0) {
				ErrorLogger::logWarning("(MineralShard::Update) Many Intersection tests");
				m_velocity *= 0;
				break;
			}
			else
				tests--;
		}

		//movement
		move(m_velocity * (float)m_dtAccumulation);

		m_dtAccumulation = 0; // reset
	}
}

void MineralShard::addForce(float3 force)
{
	m_velocity += force;
}

void MineralShard::setVelocity(float3 velocity)
{
	m_velocity = velocity;
}

void MineralShard::setModel(std::string modelName)
{
	m_mesh.load(modelName);
}

void MineralShard::setColor(float3 color)
{
	m_mesh.setColor(color);

	m_light.setDiffuseColor(color);
	m_light.setSpecularColor(color);
}

void MineralShard::init(std::string modelName, float3 color)
{
	m_sparkle = getScene()->createGameObject<ParticleSystem>();
	m_sparkle->loadPreset("mineralSparkle");
	std::shared_ptr<ParticleCache> cache = m_sparkle->getCache("Cache");
	if (cache.get()) {
		cache->getDescription().colors[0] = color;
		cache->getDescription().meshShape.load(modelName);
	}

	setModel(modelName);
	setColor(color);
}



