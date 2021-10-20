#pragma once
#include "SimpleDirectX.h"
class PipelineInstance;

class SSAO
{
private:
	struct SSAOBuffer
	{
		float3 kernels[16];
		float2 noiseScale;
		float nrKernels;
		float radius;
	};
	ConstantBuffer<SSAOBuffer> m_cbuffer;
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_randomTexture;
	int m_nrKernels;
	float m_radius;

	std::shared_ptr<PipelineInstance> m_pipelineInstance;
private:
	void createKernels(float3 outKernels[]); // Creates the kernels/sampling points 
public:
	void init();
	void createConstantBuffer();
	void createRandomTexture();
	void bind(int slot);
	ID3D11ShaderResourceView* getTexture();

};

//todo: imgui inställningar för nrKernels och radius