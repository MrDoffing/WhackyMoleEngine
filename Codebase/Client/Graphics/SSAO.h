#pragma once
#include "SimpleDirectX.h"
class SSAO
{
private:
	struct SSAOBuffer
	{
		float3 kernels[16];
	};
	ConstantBuffer<SSAOBuffer> m_cbuffer;

private:
	void createKernels(float3 outKernels[], int nrKernels = 16); // Creates the kernels/sampling points 
public:
	void createConstantBuffer();
	void bind(int slot);
};