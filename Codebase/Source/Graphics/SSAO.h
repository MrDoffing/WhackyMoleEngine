#pragma once
#include "SimpleDirectX.h"
#include "Events.h"
class PipelineInstance;

class SSAO : public EventListener
{
private:
	struct HBAOBuffer 
	{
		float radius = 2.0f;
		float bias = 0.1f;
		float powerExponent = 2.0f;
		float aoMultiplier = 1.0f;
		float falloffRadius = 1.0f;
		float applyLimit = 0.f;
		float2 noiseScale = float2(1, 1);
	};
	HBAOBuffer m_bufferData;
	ConstantBuffer<HBAOBuffer> m_cbuffer;
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_randomTexture;

	std::shared_ptr<PipelineInstance> m_pipelineInstance;
	bool m_enabled = true;
	bool m_updatedBuffer = false;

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
