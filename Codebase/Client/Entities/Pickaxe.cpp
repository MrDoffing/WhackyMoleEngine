#include "pch.h"
#include "Pickaxe.h"
#include "Graphics.h"
#include "Client.h"

void Pickaxe::_draw(const float4x4& matrix)
{
	Graphics::getInstance()->debugDraw_model(
		"Pickaxe.fbx",
		this->getPosition(),
		this->getRotation(),
		this->getScale(),
		Client::getInstance()->getMyColor() * 2.0f);
}

Pickaxe::Pickaxe() : GameObject(Identifier::GetClassID<Pickaxe>(), PhysicsType::Dynamic)
{
	physicsActive(false);
}

Pickaxe::~Pickaxe()
{
}

DirectX::BoundingBox Pickaxe::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void Pickaxe::update(double dt)
{
	Camera& camera = Graphics::getInstance()->getCamera(0);
	float3 pos = this->getPosition();
	float3 rotation;

	if (m_enemy)
	{
		rotation = this->getRotation();
	}
	else
	{
		pos += (camera.getUp() * -0.2f);
		pos += (camera.getForward() * 0.09f);
		pos += (camera.getRight() * 0.1f);
		this->setPosition(pos);

		rotation = camera.getRotation();
	}
	
	if (m_animationParameters.play == false)
	{
		
		this->setRotation(float3(-5.5f, 0.f, 0.f) + rotation);

	}
	else //Play hit animation
	{
		
		if(m_animationParameters.t >= 1)
		{
			m_animationParameters.rewind = true;
			
		}
		else if (m_animationParameters.t < 0)
		{
			m_animationParameters.play = false;
			m_animationParameters.rewind = false;
			m_animationParameters.t = 0;
		}
		
		if (m_animationParameters.rewind == false)
		{
			m_animationParameters.t += (float)dt * 5.f;
		}
		else
		{
			m_animationParameters.t -= (float)dt * 5.f;
		}
			
		float3 currentRot = (m_animationParameters.startRot * (1 - m_animationParameters.t)) + (m_animationParameters.endRot * m_animationParameters.t) + rotation;
		this->setRotation(currentRot);
	}
}

void Pickaxe::setTransform(float3 pos, float3 rot, float3 scale)
{
	this->setPosition(pos);
	this->setRotation(rot);
	this->setScale(scale);
}

void Pickaxe::startAnimation(bool start)
{
	m_animationParameters.play = start;
}

void Pickaxe::setPickaxeSettings(float hitSphereRadius, float offset, float range)
{
	m_pickaxeSettings.hitSphereRadius = hitSphereRadius;
	m_pickaxeSettings.offset = offset;
	m_pickaxeSettings.range = range;
}

void Pickaxe::setPickaxeRadius(float hitSphereRadius)
{
	m_pickaxeSettings.hitSphereRadius = hitSphereRadius;
}

void Pickaxe::setPickaxeoffset(float offset)
{
	m_pickaxeSettings.offset = offset;
}

void Pickaxe::setPickaxeRange(float range)
{
	m_pickaxeSettings.range = range;
}

float Pickaxe::getRadius()
{
	return m_pickaxeSettings.hitSphereRadius;
}

float Pickaxe::getOffset()
{
	return m_pickaxeSettings.offset;
}

float Pickaxe::getRange()
{
	return m_pickaxeSettings.range;
}

void Pickaxe::setEnemy()
{
	m_enemy = true;
}
