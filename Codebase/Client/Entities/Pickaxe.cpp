#include "pch.h"
#include "Pickaxe.h"
#include "Graphics.h"
#include "Client.h"

void Pickaxe::_draw(const float4x4& matrix)
{
	m_mesh.draw(matrix);
}

Pickaxe::Pickaxe()
{
	m_nodeIndex = 0;
	//m_swingAnimation.nodes.push_back({ float3(-5.5f, 0.f, 0.f), 3.0f });
	m_swingAnimation.nodes.push_back({ DirectX::SimpleMath::Quaternion(), 3.0f });

	// This animation have a bug, looks differente when looking up or down 
	//m_swingAnimation.nodes.push_back({ float3(-7.0f, -0.5f, 0.f), 7.0f });
	//m_swingAnimation.nodes.push_back({ float3(-4.0f, -0.5f, 0.f), 5.0f });
	m_swingAnimation.nodes.push_back({ DirectX::SimpleMath::Quaternion(), 7.0f });
	m_swingAnimation.nodes.push_back({ DirectX::SimpleMath::Quaternion(), 5.0f });

	// This animation does not have this bug but is a bit more boring
	//m_swingAnimation.nodes.push_back({ float3(-7.0f, 0.f, 0.f), 7.0f });
	//m_swingAnimation.nodes.push_back({ float3(-4.0f, 0.f, 0.f), 5.0f });
	m_swingAnimation.nodes.push_back({ DirectX::SimpleMath::Quaternion(), 7.0f });
	m_swingAnimation.nodes.push_back({ DirectX::SimpleMath::Quaternion(), 5.0f });

	//m_swingAnimation.nodes.push_back({ float3(-5.5f, 0.f, 0.f), 1.0f });
	m_swingAnimation.nodes.push_back({ DirectX::SimpleMath::Quaternion(), 1.0f });

	m_currentNode = m_swingAnimation.nodes[0];
	m_nextNode = m_swingAnimation.nodes[1];

	m_swingAnimation.speed = 2.0f;

	setEnemy(false);

	m_mesh.load("Pickaxe.fbx");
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
	DirectX::SimpleMath::Quaternion rotation;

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

	if (m_swingAnimation.playing == false)
	{
		//this->setRotation(float3(-5.5f, 0.f, 0.f) + rotation);
		this->setRotation(DirectX::SimpleMath::Quaternion() + rotation);
	}
	else //Play hit animation
	{

		if (m_swingAnimation.t >= 1)
		{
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

		m_swingAnimation.t += (float)dt * m_currentNode.speed * m_swingAnimation.speed;
		DirectX::SimpleMath::Quaternion currentRot = Lerp<DirectX::SimpleMath::Quaternion>(m_currentNode.rotation, m_nextNode.rotation, m_swingAnimation.t) + rotation;	// Lerp movement between two animation nodes
		this->setRotation(currentRot);
	}
}

void Pickaxe::setTransform(float3 pos, DirectX::SimpleMath::Quaternion rot, float3 scale)
{
	this->setPosition(pos);
	this->setRotation(rot);
	this->setScale(scale);
}

void Pickaxe::startAnimation(bool start)
{
	this->setRotation(float3(-5.5f, 0.f, 0.f) + Graphics::getInstance()->getCamera(0).getRotation());
	m_swingAnimation.playing = false;
	m_nodeIndex = 0;
	m_currentNode = m_swingAnimation.nodes[0];
	m_nextNode = m_swingAnimation.nodes[1];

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

void Pickaxe::setEnemy(bool state)
{
	m_enemy = state;
	m_mesh.setRenderingSpace(state ?
		DrawableMesh::RenderingSpace::WorldSpace :
		DrawableMesh::RenderingSpace::ViewSpace | DrawableMesh::RenderingSpace::WorldSpace);
}
