#pragma once
#include "SimpleDirectX.h"
class PipelineInstance;

class SSAO
{
private:
	struct SSAOBuffer
	{
		float3 kernels[16];
	};
	ConstantBuffer<SSAOBuffer> m_cbuffer;
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_randomTexture;

	std::shared_ptr<PipelineInstance> m_pipelineInstance;
private:
	void createKernels(float3 outKernels[], int nrKernels = 16); // Creates the kernels/sampling points 
public:
	void init();
	void createConstantBuffer();
	void createRandomTexture();
	void bind(int slot);
	ID3D11ShaderResourceView* getTexture();

};