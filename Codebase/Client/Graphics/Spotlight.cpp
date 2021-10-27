#include "pch.h"
#include "Spotlight.h"
#include "Graphics.h"
#include "TextureRepository.h"

Spotlight::Spotlight()
{
}

Spotlight::Spotlight(float3 position, float3 direction, float radius, float angle, float falloffPower, float3 diffuseColor, float3 specularColor)
{
	setPosition(position);
	setDirection(direction);
	setRadius(radius);
	setAngle(angle);
	setFalloffPower(falloffPower);
	setDiffuseColor(diffuseColor);
	setSpecularColor(specularColor);
}

void Spotlight::setPosition(float3 position)
{
	m_light->m_data.m_position = position;
}

float3 Spotlight::getPosition() const
{
	return m_light->m_data.m_position;
}

void Spotlight::setRadius(float radius)
{
	m_light->m_data.m_radius = radius;
}

float Spotlight::getRadius() const
{
	return m_light->m_data.m_radius;
}

void Spotlight::setDirection(float3 direction)
{
	direction.Normalize();
	m_light->m_data.m_direction = direction;
}

float3 Spotlight::getDirection() const
{
	return m_light->m_data.m_direction;
}

void Spotlight::setAngle(float angle)
{
	m_light->m_data.m_angle = angle;
}

float Spotlight::getAngle() const
{
	return m_light->m_data.m_angle;
}

void Spotlight::setFalloffPower(float power)
{
	m_light->m_data.m_falloffPower = power;
}

float Spotlight::getFalloffPower() const
{
	return m_light->m_data.m_falloffPower;
}

void Spotlight::setDiffuseColor(float3 color)
{
	m_light->m_data.m_diffuseColor = color;
}

float3 Spotlight::getDiffuseColor() const
{
	float3 color = float3(
		m_light->m_data.m_diffuseColor.x,
		m_light->m_data.m_diffuseColor.y,
		m_light->m_data.m_diffuseColor.z);
	return color;
}

void Spotlight::setSpecularColor(float3 color)
{
	m_light->m_data.m_specularColor = color;
}

float3 Spotlight::getSpecularColor() const
{
	float3 color = float3(
		m_light->m_data.m_specularColor.x,
		m_light->m_data.m_specularColor.y,
		m_light->m_data.m_specularColor.z);
	return color;
}

void Spotlight::setLightCookie(std::string textureName)
{
	std::shared_ptr<TextureResource> resource = TextureRepository::getInstance()->get(textureName);
	if (resource.get()) 
	{
		m_light->m_srv_lightCookie = resource->m_texture.getSRV();
		m_light->m_data.useTexture = true;
	}
}

void Spotlight::draw()
{
	Graphics::getInstance()->pushLight(m_light);
}
