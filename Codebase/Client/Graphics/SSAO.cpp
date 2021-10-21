#include "pch.h"
#include "SSAO.h"
#include "Graphics.h"

void SSAO::createKernels(float4 outKernels[])
{
	float4 kernel;
	for (size_t i = 0; i < m_bufferData.nrKernels; i++)
	{
		kernel.x = RandomFloat(-1, 1);
		kernel.y = RandomFloat(-1, 1);
		kernel.z = RandomFloat(0, 1);
		kernel.w = 0;
		kernel.Normalize();

		float scale = float(i) / float(m_bufferData.nrKernels);
		scale = Lerp(0.1f, 1.f, scale * scale);
		kernel *= scale;

		outKernels[i] = kernel;
	}
}

void SSAO::init()
{
	createConstantBuffer();
	createRandomTexture();
}

void SSAO::createConstantBuffer()
{
	m_bufferData.nrKernels = 16;
	m_bufferData.radius = 0.2f;
	m_bufferData.radius2 = 3.f;
	m_bufferData.intensityMul = 1.f;
	m_bufferData.intensityPow = 1.f;
	createKernels(m_bufferData.kernels);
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
	bool changed = false;

	if (ImGui::Begin("SSAO settings"))
	{
		ImGui::SetNextItemWidth(150);
		if (ImGui::SliderFloat("radius: ", &m_bufferData.radius, 0, 2, "%.01f"))
		{
			changed = true;
		}
		ImGui::SetNextItemWidth(150);
		if (ImGui::SliderFloat("radius2: ", &m_bufferData.radius2, 2, 5, "%.5f"))
		{
			changed = true;
		}
		ImGui::SetNextItemWidth(150);
		if (ImGui::SliderFloat("intensityPow: ", &m_bufferData.intensityPow, 1, 4, "%.1f"))
		{
			changed = true;
		}
		ImGui::SetNextItemWidth(150);
		if (ImGui::SliderFloat("intensityMul: ", &m_bufferData.intensityMul, 1, 4, "%.1f"))
		{
			changed = true;
		}
		ImGui::SetNextItemWidth(150);
		if (ImGui::SliderFloat("nrKernels: ", &m_bufferData.nrKernels, 1, 16, "%.f"))
		{
			changed = true;
		}

		ImGui::Checkbox("Enable", &m_enabled);
	}
	ImGui::End();
	if (changed)
	{
		m_cbuffer.set(m_bufferData);
		m_cbuffer.updateBuffer();
	}
}

ID3D11ShaderResourceView* SSAO::getTexture()
{
	return m_randomTexture.Get();
}
