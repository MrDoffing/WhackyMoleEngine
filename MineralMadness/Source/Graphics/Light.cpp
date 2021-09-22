#include "pch.h"
#include "Light.h"
#include "Graphics.h"

void Light::setPosition(float3 position)
{
	m_light->m_data.m_position = position;
}

float3 Light::getPosition() const
{
	return m_light->m_data.m_position;
}

void Light::setRadius(float radius)
{
	m_light->m_data.m_radius = radius;
}

float Light::getRadius() const
{
	return m_light->m_data.m_radius;
}

void Light::setDiffuseColor(float3 color)
{
	m_light->m_data.m_diffuseColor = float4(color.x, color.y, color.z, 1);
}

float3 Light::getDiffuseColor() const
{
	float3 color = float3(
		m_light->m_data.m_diffuseColor.x,
		m_light->m_data.m_diffuseColor.y,
		m_light->m_data.m_diffuseColor.z);
	return color;
}

void Light::setSpecularColor(float3 color)
{
	m_light->m_data.m_specularColor = float4(color.x, color.y, color.z, 1);
}

float3 Light::getSpecularColor() const
{
	float3 color = float3(
		m_light->m_data.m_specularColor.x,
		m_light->m_data.m_specularColor.y,
		m_light->m_data.m_specularColor.z);
	return color;
}

void Light::draw()
{
	Graphics::getInstance()->pushLight(m_light);
}
