#include "pch.h"
#include "DepositStationSpotlight.h"
#include "MeshRepository.h"



void DepositStationSpotlight::updateSpotlightAnimationDirections()
{
	//float x = RandomFloat(0.1f, 1.f);//, RandomFloat(-1.f,-0.1f) };
	float x = RandomFloat(m_animationRange.x, m_animationRange.y);

	m_animationDirStart = m_spotLight.getDirection();

	float3 direction = float3(x, RandomFloat(-0.2f, 0.8f), RandomFloat(-0.7f, 0.7f));
	direction = float3::TransformNormal(direction, getRotationMatrix());
	m_animationDirEnd = direction;
}

void DepositStationSpotlight::updateSpotlights(double dt)
{
	m_animationTime += (float)dt;
	const float phaseTime = 2.f;
	if (m_animationTime > phaseTime)
	{
		m_animationTime -= phaseTime;
		updateSpotlightAnimationDirections();
	}
	float inter = m_animationTime / phaseTime;
	float3 dir = Lerp(m_animationDirStart, m_animationDirEnd, inter);
	m_spotLight.setDirection(dir);
	m_spotLightMesh.lookTo(dir);
}

void DepositStationSpotlight::_draw(const float4x4& matrix)
{
}


DepositStationSpotlight::DepositStationSpotlight() :GameObject(Identifier::GetClassID<DepositStationSpotlight>(), PhysicsType::Static, false)
{
	m_animationTime = 0.f;
}

DepositStationSpotlight::~DepositStationSpotlight()
{
}



void DepositStationSpotlight::initSpotLight(float i, float2 animRange)
{
	float3 pos = float3::Transform(float3(powf(-1, i) * 0.1f, 0.53f, 0.f), getMatrix());
	float3 dir = float3::TransformNormal(float3(powf(-1, i), 1.f, 0.f), getRotationMatrix());

	m_spotLight = Spotlight(pos, 5, m_spotLightColors[1], dir, DirectX::XM_PI / 5, 2);
	m_spotLight.setLightCookie("mine-wagon.png");
	m_spotLight.enableShadowMapping();
	m_spotLight.setVolymetricLight(true);

	m_spotLightMesh.setPosition(pos);
	m_spotLightMesh.load("BankSpotlight.fbx");

	updateSpotlightAnimationDirections();
	updateSpotlightAnimationDirections();
}


void DepositStationSpotlight::setPosition(float3 position)
{
	GameObject::setPosition(position);
	//m_spotLightMesh.setPosition(position);
	m_spotLight.setPosition(position);
}



void DepositStationSpotlight::draw(const float4x4& matrix)
{
	m_spotLightMesh.draw(matrix);
	m_spotLight.draw();
}

void DepositStationSpotlight::update(double dt)
{
	//updateSpotlightAnimationDirections();
	updateSpotlights(dt);

	float3 lightPos = m_spotLight.getPosition();
	float3 meshPos = m_spotLightMesh.getPosition();
	
	//ErrorLogger::log("DepositStationSpotlight::update: lightPos: " + std::to_string(lightPos.x) + ", " + std::to_string(lightPos.y) + ", " + std::to_string(lightPos.z));
	//ErrorLogger::log("DepositStationSpotlight::update: meshPos:  " + std::to_string(meshPos.x) + ", " + std::to_string(meshPos.y) + ", " + std::to_string(meshPos.z));
}



DirectX::BoundingBox DepositStationSpotlight::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}
