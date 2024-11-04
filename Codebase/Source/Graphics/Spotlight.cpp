#include "pch.h"
#include "Spotlight.h"
#include "Graphics.h"

void Spotlight::createDSV(DirectX::XMINT2 size)
{
	// texture 2d
	Microsoft::WRL::ComPtr<ID3D11Texture2D> tex;
	CreateTexture2D(
		tex,
		size,
		DXGI_FORMAT_R16_TYPELESS,
		D3D11_USAGE_DEFAULT,
		D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE,
		NULL);

	// depth stencil view
	D3D11_DEPTH_STENCIL_VIEW_DESC viewDesc;
	ZeroMemory(&viewDesc, sizeof(D3D11_DEPTH_STENCIL_VIEW_DESC));
	viewDesc.Format = DXGI_FORMAT_D16_UNORM;
	viewDesc.ViewDimension = D3D11_DSV_DIMENSION::D3D11_DSV_DIMENSION_TEXTURE2D;
	viewDesc.Flags = 0;
	viewDesc.Texture2D.MipSlice = 0;
	HRESULT hr2 = GetDevice()->CreateDepthStencilView(tex.Get(), &viewDesc, m_light->m_dsv_shadowMap.ReleaseAndGetAddressOf());
	if (FAILED(hr2))
		ErrorLogger::logError("(Spotlight::createDepthBuffer) Failed creating depth stencil view!", hr2);

	// Shader Resource View
	D3D11_SHADER_RESOURCE_VIEW_DESC shaderResourceViewDesc;
	ZeroMemory(&shaderResourceViewDesc, sizeof(D3D11_SHADER_RESOURCE_VIEW_DESC));
	shaderResourceViewDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
	shaderResourceViewDesc.Format = DXGI_FORMAT_R16_UNORM;
	shaderResourceViewDesc.Texture2D.MipLevels = 1;

	HRESULT hr3 = GetDevice()->CreateShaderResourceView(tex.Get(), &shaderResourceViewDesc, m_light->m_srv_shadowMap.ReleaseAndGetAddressOf());
	if (FAILED(hr3))
		ErrorLogger::logError("(Spotlight::createDSV) Failed creating depth shader resource view!", hr3);
}

Spotlight::Spotlight()
{
}

Spotlight::Spotlight(float3 position, float intensity, float3 color, float3 direction, float angle, float falloffPower)
{
	setPosition(position);
	setIntensity(intensity);
	setColor(color);
	setDirection(direction);
	setAngle(angle);
	setFalloffPower(falloffPower);
}

void Spotlight::setPosition(float3 position)
{
	m_light->m_data.m_position = position;
	m_light->m_camera.setPosition(position);
}

float3 Spotlight::getPosition() const
{
	return m_light->m_data.m_position;
}

void Spotlight::setRadius(float radius)
{
	m_light->m_data.m_radius = radius;
	m_light->m_data.m_intensity = SpotlightBufferData::calcIntensityFromRadius(radius);
	m_light->m_camera.projectionProperties().m_farPlane = max(0.1f, radius);
	m_light->m_camera.projectionProperties().m_nearPlane = 0.1f;
}

float Spotlight::getRadius() const
{
	return m_light->m_data.m_radius;
}

void Spotlight::setIntensity(float intensity)
{
	m_light->m_data.m_intensity = intensity;
	m_light->m_data.m_radius = SpotlightBufferData::calcRadiusFromIntensity(intensity);
	m_light->m_camera.projectionProperties().m_farPlane = max(1.f, m_light->m_data.m_radius);
	m_light->m_camera.projectionProperties().m_nearPlane = 0.1f;
}

float Spotlight::getIntensity() const
{
	return m_light->m_data.m_intensity;
}

void Spotlight::setDirection(float3 direction)
{
	direction.Normalize();
	m_light->m_data.m_direction = direction;
	m_light->m_camera.lookTo(direction);
}

float3 Spotlight::getDirection() const
{
	return m_light->m_data.m_direction;
}

void Spotlight::setAngle(float angle)
{
	m_light->m_data.m_angle = angle;
	m_light->m_camera.projectionProperties().m_fieldOfView = angle * 2;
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

void Spotlight::setColor(float3 color)
{
	m_light->m_data.m_color = color;
}

float3 Spotlight::getColor() const
{
	return m_light->m_data.m_color;
}

void Spotlight::setLightCookie(std::string textureName)
{
	if (textureName == "")
		m_tex_lightCookie = Resource<Texture>(); // reset
	else
		m_tex_lightCookie = TextureRepository::getInstance()->get(textureName, false);
}

void Spotlight::setVolymetricLight(bool state)
{
	m_light->m_useVolymetricLight = state;
}

bool Spotlight::getVolymetricLight() const
{
	return m_light->m_useVolymetricLight;
}

void Spotlight::enableShadowMapping(DirectX::XMINT2 depthViewSize)
{
	createDSV(depthViewSize);
	m_light->m_camera.projectionProperties().m_aspectRatio = (float)depthViewSize.x / depthViewSize.y;
	m_light->m_useShadowMapping = true;
}

void Spotlight::disableShadowMapping()
{
	m_light->m_useShadowMapping = false;
	m_light->m_dsv_shadowMap.Reset();
	m_light->m_srv_shadowMap.Reset();
}

bool Spotlight::usingShadowMapping() const
{
	return m_light->m_useShadowMapping;
}

void Spotlight::draw()
{
	if (m_tex_lightCookie.isLoaded())
		m_light->m_srv_lightCookie = m_tex_lightCookie.get().getSRV();
	else
		m_light->m_srv_lightCookie.Reset();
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
