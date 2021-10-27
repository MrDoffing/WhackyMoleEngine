#include "pch.h"
#include "PointLight.h"
#include "Graphics.h"

PointLight::PointLight()
{
}

PointLight::PointLight(float3 position, float radius, float3 diffuseColor, float3 specularColor)
{
	setPosition(position);
	setRadius(radius);
	setDiffuseColor(diffuseColor);
	setSpecularColor(specularColor);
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
}

float PointLight::getRadius() const
{
	return m_light->m_data.m_radius;
}

void PointLight::setDiffuseColor(float3 color)
{
	m_light->m_data.m_diffuseColor = float4(color.x, color.y, color.z, 1);
}

float3 PointLight::getDiffuseColor() const
{
	float3 color = float3(
		m_light->m_data.m_diffuseColor.x,
		m_light->m_data.m_diffuseColor.y,
		m_light->m_data.m_diffuseColor.z);
	return color;
}

void PointLight::setSpecularColor(float3 color)
{
	m_light->m_data.m_specularColor = float4(color.x, color.y, color.z, 1);
}

float3 PointLight::getSpecularColor() const
{
	float3 color = float3(
		m_light->m_data.m_specularColor.x,
		m_light->m_data.m_specularColor.y,
		m_light->m_data.m_specularColor.z);
	return color;
}

void PointLight::draw()
{
	Graphics::getInstance()->pushLight(m_light);
}
