#include "pch.h"
#include "SSAO.h"
#include "Graphics.h"

void SSAO::createKernels(float3 outKernels[])
{
	float3 kernel;
	for (size_t i = 0; i < m_nrKernels; i++)
	{
		kernel.x = RandomFloat(-1, 1);
		kernel.y = RandomFloat(-1, 1);
		kernel.z = RandomFloat(0, 1);
		kernel.Normalize();

		float scale = float(i) / float(m_nrKernels);
		scale = Lerp(0.1f, 1.f, scale * scale);
		kernel *= scale;

		outKernels[i] = kernel;
	}
}

void SSAO::init()
{
	m_nrKernels = 16;
	m_radius = 0.5f;
	createConstantBuffer();
	createRandomTexture();
}

void SSAO::createConstantBuffer()
{
	SSAOBuffer buffData;
	createKernels(buffData.kernels);
	int screenSizeX = Graphics::getInstance()->getScreenSize().x;
	int screenSizeY = Graphics::getInstance()->getScreenSize().y;
	buffData.noiseScale = float2(screenSizeX / float(4), screenSizeY / float(4));

	buffData.nrKernels = m_nrKernels;
	buffData.radius = m_radius;

	m_cbuffer.init();
	m_cbuffer.set(buffData);
	m_cbuffer.updateBuffer();
}

void SSAO::createRandomTexture()
{
	float3 noise[16] = { float3(0.1,0.4,0.9) };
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

ID3D11ShaderResourceView* SSAO::getTexture()
{
	return m_randomTexture.Get();
}

