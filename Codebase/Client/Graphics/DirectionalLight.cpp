#include "pch.h"
#include "DirectionalLight.h"
#include "Graphics.h"
#include "TextureRepository.h"

DirectionalLight::DirectionalLight()
{
}

DirectionalLight::DirectionalLight(float3 position, float3 direction, float radius, float angle, float falloffPower, float3 diffuseColor, float3 specularColor)
{
	setPosition(position);
	setDirection(direction);
	setRadius(radius);
	setAngle(angle);
	setFalloffPower(falloffPower);
	setDiffuseColor(diffuseColor);
	setSpecularColor(specularColor);
}

void DirectionalLight::setPosition(float3 position)
{
	m_light->m_data.m_position = position;
}

float3 DirectionalLight::getPosition() const
{
	return m_light->m_data.m_position;
}

void DirectionalLight::setRadius(float radius)
{
	m_light->m_data.m_radius = radius;
}

float DirectionalLight::getRadius() const
{
	return m_light->m_data.m_radius;
}

void DirectionalLight::setDirection(float3 direction)
{
	direction.Normalize();
	m_light->m_data.m_direction = direction;
}

float3 DirectionalLight::getDirection() const
{
	return m_light->m_data.m_direction;
}

void DirectionalLight::setAngle(float angle)
{
	m_light->m_data.m_angle = angle;
}

float DirectionalLight::getAngle() const
{
	return m_light->m_data.m_angle;
}

void DirectionalLight::setFalloffPower(float power)
{
	m_light->m_data.m_falloffPower = power;
}

float DirectionalLight::getFalloffPower() const
{
	return m_light->m_data.m_falloffPower;
}

void DirectionalLight::setDiffuseColor(float3 color)
{
	m_light->m_data.m_diffuseColor = color;
}

float3 DirectionalLight::getDiffuseColor() const
{
	float3 color = float3(
		m_light->m_data.m_diffuseColor.x,
		m_light->m_data.m_diffuseColor.y,
		m_light->m_data.m_diffuseColor.z);
	return color;
}

void DirectionalLight::setSpecularColor(float3 color)
{
	m_light->m_data.m_specularColor = color;
}

float3 DirectionalLight::getSpecularColor() const
{
	float3 color = float3(
		m_light->m_data.m_specularColor.x,
		m_light->m_data.m_specularColor.y,
		m_light->m_data.m_specularColor.z);
	return color;
}

void DirectionalLight::setLightCookie(std::string textureName)
{
	std::shared_ptr<TextureResource> resource = TextureRepository::getInstance()->get(textureName);
	if (resource.get()) 
	{
		m_light->m_srv_lightCookie = resource->m_texture.getSRV();
		m_light->m_data.useTexture = true;
	}
}

void DirectionalLight::draw()
{
	Graphics::getInstance()->pushLight(m_light);
}
