#include "pch.h"
#include "DepositStationSpotlight.h"
#include "MeshRepository.h"



void DepositStationSpotlight::updateSpotlightAnimationDirections()
{
	float x = RandomFloat(m_animationRange.x, m_animationRange.y);

	m_animationDirStart = m_spotLight.getDirection();

	float3 direction = float3(x, RandomFloat(-0.2f, 0.8f), RandomFloat(-0.7f, 0.7f));
	direction = float3::TransformNormal(direction, getRotationMatrix());
	m_animationDirEnd = direction;
}

void DepositStationSpotlight::updateAnimation(double dt)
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

	for (int i = 0; i < SpotlightState::Count; i++)
	{
		m_spotLightMeshs[i].lookTo(dir);
	}
}

void DepositStationSpotlight::_draw(const float4x4& matrix)
{
}



DepositStationSpotlight::DepositStationSpotlight() :GameObject(Identifier::GetClassID<DepositStationSpotlight>(), PhysicsType::Static, false)
{
}

DepositStationSpotlight::~DepositStationSpotlight()
{
}



void DepositStationSpotlight::initSpotLight(float3 position, float3 direction, float2 animRange)
{
	m_animationRange = animRange;
	setPosition(position);

	m_spotLight = Spotlight(position, 5, m_spotLightColors[m_currentState], direction, DirectX::XM_PI / 5, 2);
	m_spotLight.setLightCookie("mine-wagon.png");
	m_spotLight.enableShadowMapping();
	m_spotLight.setVolymetricLight(true);

	for (int i = 0; i < SpotlightState::Count; i++)
	{
		m_spotLightMeshs[i].load(m_spotLightMeshNames[i]);
	}

	updateSpotlightAnimationDirections();
	updateSpotlightAnimationDirections();
}

void DepositStationSpotlight::setState(SpotlightState state)
{
	if (m_currentState != state)
	{
		m_currentState = state;
		m_currentMeshIndex = state;
		m_spotLight.setColor(m_spotLightColors[state]);
		bool m_blinkRed = false;
	}
}



void DepositStationSpotlight::draw(const float4x4& matrix)
{
	float3 position = getPosition();

	ErrorLogger::log(std::to_string(m_currentMeshIndex));

	m_spotLightMeshs[m_currentMeshIndex].setPosition(position);
	m_spotLightMeshs[m_currentMeshIndex].draw();
	m_spotLight.setPosition(position);
	m_spotLight.draw();
}

void DepositStationSpotlight::update(double dt)
{
	
	switch (m_currentState)
	{
	case SpotlightState::Inactive:
		break;
	case SpotlightState::Available:
		updateAnimation(dt);
		break;
	case SpotlightState::Depositing:
		updateAnimation(dt);
		break;
	case SpotlightState::Contested:
		m_currentBlinkTime += (float)dt;

		if (m_currentBlinkTime >= m_blinkTime)
		{
			m_currentBlinkTime -= m_blinkTime;

			if (m_blinkRed)
			{
				m_spotLight.setColor(m_spotLightColors[3]);
				m_currentMeshIndex = 3;
			}
			else
			{
				m_spotLight.setColor(m_spotLightColors[0]);
				m_currentMeshIndex = 0;
			}
			m_blinkRed = !m_blinkRed;
		}

		updateAnimation(dt * 2.f);
		break;
	default:
		m_currentMeshIndex = SpotlightState::Inactive;
		m_spotLight.setColor(m_spotLightColors[0]);
		break;
	}

}



DirectX::BoundingBox DepositStationSpotlight::getLocalBoundingBox() const
{
	return m_spotLightMeshs[m_currentMeshIndex].getLocalBoundingBox();
}
