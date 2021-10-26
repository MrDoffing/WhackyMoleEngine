#pragma once
#include "SimpleDirectX.h"
#include "Events.h"
class PipelineInstance;

class SSAO : public EventListener
{
private:
	struct SSAOBuffer 
	{
		float4 kernels[16];
		float2 noiseScale;
		float nrKernels;
		float radius;
		float radius2;
		float intensityMul;
		float intensityPow;
		float padding;
	};
	SSAOBuffer m_bufferData;
	ConstantBuffer<SSAOBuffer> m_cbuffer;
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_randomTexture;

	std::shared_ptr<PipelineInstance> m_pipelineInstance;
	bool m_enabled = true;
private:
	void createKernels(float4 outKernels[]); // Creates the kernels/sampling points 
	
protected:
	void onEvent(const Event* e) override;
public:
	void init();
	void createConstantBuffer();
	void createRandomTexture();
	void bind(int slot);
	void updateBuffers();
	ID3D11ShaderResourceView* getTexture();

	bool isEnabled() const;
};

//todo: imgui inställningar för nrKernels och radius