#include "pch.h"
#include "SSAO.h"
#include "Graphics.h"

void SSAO::onEvent(const Event* e)
{
	EventID id = e->getID();
	if (DelegateResolutionEvent::getEventID() == id)
	{
		int screenSizeX = Graphics::getInstance()->getScreenSize().x;
		int screenSizeY = Graphics::getInstance()->getScreenSize().y;
		m_bufferData.noiseScale = float2(screenSizeX / float(4), screenSizeY / float(4));
		m_cbuffer.set(m_bufferData);
		m_cbuffer.updateBuffer();
	}
}

bool SSAO::isEnabled() const
{
	return m_enabled;
}

float SSAO::getRadiusSetting() const
{
	return m_bufferData.radius;
}

float SSAO::getRadius2Setting() const
{
	return m_bufferData.falloffRadius;
}

void SSAO::setEnabled(bool state)
{
	m_enabled = state;
}

void SSAO::setRadius(float val)
{
	m_updatedBuffer = true;
	m_bufferData.radius = val;
}

void SSAO::setRadius2(float val)
{
	m_updatedBuffer = true;
	m_bufferData.falloffRadius = val;
}

void SSAO::imgui_properties()
{
	ImGui::Checkbox("HBAO+", &m_enabled);
	ImGui::SameLine();
	if (ImGui::TreeNode("##hbao")) {
		ImGui::PushItemWidth(150);
		if (ImGui::SliderFloat("applyLimit: ", &m_bufferData.applyLimit, 0, 1, "%.3f"))
			m_updatedBuffer = true;
		if (ImGui::SliderFloat("radius: ", &m_bufferData.radius, 0.1f, 5.0f, "%.2f"))
			m_updatedBuffer = true;
		if (ImGui::SliderFloat("bias: ", &m_bufferData.bias, 0.0f, 0.5f, "%.3f"))
			m_updatedBuffer = true;
		if (ImGui::SliderFloat("powerExponent: ", &m_bufferData.powerExponent, 0.5f, 4.0f, "%.2f"))
			m_updatedBuffer = true;
		if (ImGui::SliderFloat("aoMultiplier: ", &m_bufferData.aoMultiplier, 0.5f, 3.0f, "%.2f"))
			m_updatedBuffer = true;
		if (ImGui::SliderFloat("falloffRadius: ", &m_bufferData.falloffRadius, 0.1f, 3.0f, "%.2f"))
			m_updatedBuffer = true;
		ImGui::PopItemWidth();
		ImGui::TreePop();
	}
}

void SSAO::init()
{
	createConstantBuffer();
	createRandomTexture();
	EventListener::attach<DelegateResolutionEvent>();
}

void SSAO::createConstantBuffer()
{
	m_bufferData.radius = 2.0f;
	m_bufferData.bias = 0.1f;
	m_bufferData.powerExponent = 2.0f;
	m_bufferData.aoMultiplier = 1.0f;
	m_bufferData.falloffRadius = 1.0f;
	m_bufferData.applyLimit = 0.f;
	int screenSizeX = Graphics::getInstance()->getScreenSize().x;
	int screenSizeY = Graphics::getInstance()->getScreenSize().y;
	m_bufferData.noiseScale = float2(screenSizeX / float(4), screenSizeY / float(4));

	m_cbuffer.init();
	m_cbuffer.set(m_bufferData);
	m_cbuffer.updateBuffer();
}

void SSAO::createRandomTexture()
{
	float3 noise[16] = { float3(0.1f,0.4f,0.9f) };
	for (size_t i = 0; i < 16; i++)
	{
		noise[i] = float3(
			RandomFloat(-1.f, 1.f),
			RandomFloat(-1.f, 1.f),
			0.f
		);
		noise[i].Normalize();
	}

	Microsoft::WRL::ComPtr<ID3D11Texture2D> tex2D;
	D3D11_SUBRESOURCE_DATA sd;
	sd.pSysMem = noise;
	sd.SysMemPitch = sizeof(float3) * 4;

	CreateTexture2D(tex2D, DirectX::XMINT2(4, 4),
		DXGI_FORMAT_R32G32B32_FLOAT,
		D3D11_USAGE_IMMUTABLE,
		D3D11_BIND_SHADER_RESOURCE,
		&sd);
	CreateShaderResourceView(m_randomTexture, tex2D);
}

void SSAO::bind(int slot)
{
	m_cbuffer.bindPS(slot);
}

void SSAO::updateBuffers()
{
	if (m_updatedBuffer)
	{
		m_cbuffer.set(m_bufferData);
		m_cbuffer.updateBuffer();
	}
	m_updatedBuffer = false;
}

ID3D11ShaderResourceView* SSAO::getTexture()
{
	return m_randomTexture.Get();
}
