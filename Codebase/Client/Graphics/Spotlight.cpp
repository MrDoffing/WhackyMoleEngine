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
		m_light->m_srv_lightCookie = resource->m_texture.getSRV();
}

void Spotlight::setVolymetricLight(bool state)
{
	m_light->m_useVolymetricLight = state;
}

bool Spotlight::getVolymetricLight() const
{
	return m_light->m_useVolymetricLight;
}

void Spotlight::draw()
{
	Graphics::getInstance()->pushLight(m_light);
}

void Spotlight::drawDebugLines(float3 color)
{
	auto gr = Graphics::getInstance();

	float3 pos = m_light->m_data.m_position;
	float3 dir = m_light->m_data.m_direction;
	float length = m_light->m_data.m_radius;
	float angle = m_light->m_data.m_angle;

	float3 right = float3(1, 0, 0), up = float3(0, 0, 1);
	if (abs(dir.Dot(float3(0, 1, 0))) != 1.f)
	{
		right = dir.Cross(float3(0, 1, 0));
		right.Normalize();
		up = right.Cross(dir);
		up.Normalize();
	}
	float radie = tan(angle) * length;

	gr->debugDraw_line(pos, pos + dir * length - up * radie, color);
	gr->debugDraw_line(pos, pos + dir * length + up * radie, color);
	gr->debugDraw_line(pos, pos + dir * length - right * radie, color);
	gr->debugDraw_line(pos, pos + dir * length + right * radie, color);

	int segments = 16;
	float f = 0;
	float step = (1.f / segments) * DirectX::XM_2PI;
	for (int i = 0; i < segments; i++)
	{
		float3 p1 = pos + dir * length + (right * cos(f) + up * sin(f)) * radie;
		float3 p2 = pos + dir * length + (right * cos(f + step) + up * sin(f + step)) * radie;
		gr->debugDraw_line(p1, p2, color);
		f += step;
	}
}
