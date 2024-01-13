#include "pch.h"
#include "PointLight.h"
#include "Graphics.h"

PointLight::PointLight()
{
}

PointLight::PointLight(float3 position, float intensity, float3 color)
{
	setPosition(position);
	setIntensity(intensity);
	setColor(color);
}

void PointLight::setPosition(float3 position)
{
	m_light->m_data.m_position = position;
}

float3 PointLight::getPosition() const
{
	return m_light->m_data.m_position;
}

void PointLight::setRadius(float radius)
{
	m_light->m_data.m_radius = radius;
	m_light->m_data.m_intensity = PointLightBufferData::calcIntensityFromRadius(radius);
}

float PointLight::getRadius() const
{
	return m_light->m_data.m_radius;
}

void PointLight::setIntensity(float intensity)
{
	m_light->m_data.m_intensity = intensity;
	m_light->m_data.m_radius = PointLightBufferData::calcRadiusFromIntensity(intensity);
}

float PointLight::getIntensity() const
{
	return m_light->m_data.m_intensity;
}

void PointLight::setColor(float3 color)
{
	m_light->m_data.m_color = color;
}

float3 PointLight::getColor() const
{
	return m_light->m_data.m_color;
}

void PointLight::draw()
{
	Graphics::getInstance()->pushLight(m_light);
}

void PointLight::drawDebugLines(float3 color)
{
	auto gr = Graphics::getInstance();

	float3 pos = m_light->m_data.m_position;
	float radius = m_light->m_data.m_radius;

	int steps = 36;
	for (size_t i = 0; i < steps; i++)
	{
		float normRad = ((float)i / (float)steps) * DirectX::XM_2PI;
		float normRad_next = ((float)(i + 1) / (float)steps) * DirectX::XM_2PI;
		// X-Axis
		gr->debugDraw_line(
			pos + radius * float3::Transform(float3::Forward, float4x4::CreateRotationX(normRad)),
			pos + radius * float3::Transform(float3::Forward, float4x4::CreateRotationX(normRad_next)),
			color
		);
		// Y-Axis
		gr->debugDraw_line(
			pos + radius * float3::Transform(float3::Forward, float4x4::CreateRotationY(normRad)),
			pos + radius * float3::Transform(float3::Forward, float4x4::CreateRotationY(normRad_next)),
			color
		);
		// Z-Axis
		gr->debugDraw_line(
			pos + radius * float3::Transform(float3::Up, float4x4::CreateRotationZ(normRad)),
			pos + radius * float3::Transform(float3::Up, float4x4::CreateRotationZ(normRad_next)),
			color
		);
	}
}
