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

	m_nodeIndex = 0;
	m_swingAnimation.nodes.push_back({ float3(-5.5f, 0.f, 0.f), 3.0f });
	m_swingAnimation.nodes.push_back({ float3(-7.0f, -0.5f, 0.f), 7.0f });
	m_swingAnimation.nodes.push_back({ float3(-4.0f, -0.5f, 0.f), 5.0f });
	m_swingAnimation.nodes.push_back({ float3(-5.5f, 0.f, 0.f), 1.0f });

	m_currentNode = m_swingAnimation.nodes[0];
	m_nextNode = m_swingAnimation.nodes[1];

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
	float3 position = this->getPosition();
	float3 rotation;

	if (m_enemy)
	{
		rotation = this->getRotation();
	}
	else
	{
		position += (camera.getUp() * -0.2f);
		position += (camera.getForward() * 0.09f);
		position += (camera.getRight() * 0.1f);
		this->setPosition(position);

		rotation = camera.getRotation();
	}
	
	//if (m_animationParameters.play == false)
	if (m_swingAnimation.playing == false)
	{
		this->setRotation(float3(-5.5f, 0.f, 0.f) + rotation);
	}
	else //Play hit animation
	{

		if(m_swingAnimation.t >= 1)
		{
			//m_swingAnimation.rewind = true;
			m_nodeIndex++;
			if (m_nodeIndex >= m_swingAnimation.nodes.size())
			{
				m_swingAnimation.playing = false;
				m_nodeIndex = 0;
				m_currentNode = m_swingAnimation.nodes[0];
				m_nextNode = m_swingAnimation.nodes[1];
			}
			else
			{
				m_currentNode = m_nextNode;
				m_nextNode = m_swingAnimation.nodes[m_nodeIndex];
			}

			m_swingAnimation.t = 0.0;
		}
		/*else if (m_swingAnimation.t < 0)
		{
			m_swingAnimation.playing = false;
			m_swingAnimation.rewind = false;
			m_swingAnimation.t = 0;
		}*/
		
		if (m_swingAnimation.rewind == false)
		{
			m_swingAnimation.t += (float)dt * m_currentNode.speed;
		}
		/*else
		{
			m_swingAnimation.t -= (float)dt * 5.f;
		}*/
		
		//Scene* scene = SceneItem::getScene();
		

		float3 currentRot = (m_currentNode.rotation * (1 - m_swingAnimation.t)) + (m_nextNode.rotation * m_swingAnimation.t) + rotation;
		//float3 currentPos = (m_currentNode.position * (1 - m_swingAnimation.time)) + (m_nextNode.position * m_swingAnimation.time)*getForward() + position;
		this->setRotation(currentRot);
		//this->setPosition(currentPos);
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
	//m_animationParameters.play = start;
	m_swingAnimation.playing = start;
}

bool Pickaxe::isAnimationPlaying() const
{
	return m_swingAnimation.playing;
}

bool Pickaxe::isAttacking() const
{
	bool attack = false;

	if (m_nodeIndex >= 2)
		attack = true;

	return attack;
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
