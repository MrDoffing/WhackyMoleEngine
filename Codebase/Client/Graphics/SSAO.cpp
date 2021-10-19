#include "pch.h"
#include "SSAO.h"


void SSAO::createKernels(float3 outKernels[], int nrKernels)
{
	float3 kernel;
	for (size_t i = 0; i < nrKernels; i++)
	{
		kernel.x = RandomFloat(-1, 1);
		kernel.y = RandomFloat(-1, 1);
		kernel.z = 0;
		kernel.Normalize();

		float scale = float(i) / float(nrKernels);
		scale = Lerp(0.1f, 1.f, scale * scale);
		kernel *= scale;

		outKernels[i] = kernel;
	}
}

void SSAO::createConstantBuffer()
{
	SSAOBuffer buffData;
	createKernels(buffData.kernels);

	m_cbuffer.init();
	m_cbuffer.set(buffData);
	m_cbuffer.updateBuffer();
}

void SSAO::bind(int slot)
{
	m_cbuffer.bindPS(slot);
}
