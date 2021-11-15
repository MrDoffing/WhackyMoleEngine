#pragma once
#include "PipelineState.h"
#include "Mesh.h"

class OutlineRequest : public RenderBase {
private:
	bool m_filled = false;
	bool m_hideBehindDepth = false;
	ConstantBuffer<float4> m_cbuffer_thickness;
	ConstantBuffer<float4> m_cbuffer_color;
	std::shared_ptr<Mesh> m_mesh;
	PipelineInstance m_instance_outline = PipelineInstance(PipelineStateIdentifier::State_Outline_DepthOn);
	PipelineInstance m_instance_preOutline = PipelineInstance(PipelineStateIdentifier::State_PreOutline_Filled);
public:
	void setThickness(float thickness = 0.01f);
	float getThickness() const;
	void setColor(float3 color = float3(1.f));
	float3 getColor() const;

	void setFilledState(bool state);
	bool isFilled() const;
	void hideBehindDepth(bool state);
	bool isHidingBehindDepth() const;

	void setMesh(std::shared_ptr<Mesh> mesh);

	void fillPipelineInstances(Microsoft::WRL::ComPtr<ID3D11Buffer> worldMatrix);
	PipelineInstance& getPipelineInstance_preOutline();
	PipelineInstance& getPipelineInstance_outline();

	OutlineRequest();
};

