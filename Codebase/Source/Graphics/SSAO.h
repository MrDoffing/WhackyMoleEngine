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
		float nrKernels = 0;
		float radius = 0;
		float radius2 = 0;
		float intensityMul = 0;
		float intensityPow = 0;
		float applyLimit = 0.f;
	};
	SSAOBuffer m_bufferData;
	ConstantBuffer<SSAOBuffer> m_cbuffer;
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_randomTexture;

	std::shared_ptr<PipelineInstance> m_pipelineInstance;
	bool m_enabled = true;
	bool m_updatedBuffer = false;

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
	float getRadiusSetting() const;
	float getRadius2Setting() const;

	void setEnabled(bool state);
	void setRadius(float val);
	void setRadius2(float val);

	void imgui_properties();
};

//todo: imgui inställningar för nrKernels och radius