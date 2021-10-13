#include "pch.h"
#include "Pickaxe.h"
#include "Graphics.h"

void Pickaxe::_draw(const float4x4& matrix)
{
	Graphics::getInstance()->debugDraw_model(
		"Pickaxe.fbx",
		this->getPosition(),
		this->getRotation(),
		this->getScale(),
		float3(0.f, 0.f, 0.f));
}

Pickaxe::Pickaxe()
{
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

	pos += (camera.getUp() * -0.2f);
	pos += (camera.getForward() * 0.09f);
	pos += (camera.getRight() * 0.1f);
	this->setPosition(pos);
	
	if (m_hitAnimation == false)
	{
		
		this->setRotation(float3(-5.5f, 0.f, 0.f) + camera.getRotation());

	}
	else 
	{
		
		if(t >= 1)
		{
			m_rewind = true;
			
		}
		else if (t < 0)
		{
			m_hitAnimation = false;
			m_rewind = false;
			t = 0;
		}
		
		if (m_rewind == false)
		{
			t += dt+ 0.01f;
		}
		else
		{
			t -= dt+ 0.01f;
		}
			
		float3 currentRot = (startRot * (1 - t)) + (endRot * t) + camera.getRotation();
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
	m_hitAnimation = start;
}
