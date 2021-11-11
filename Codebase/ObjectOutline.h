#pragma once
#include "Drawable.h"
#include "PipelineState.h"
#include "Mesh.h"

class ObjectOutline : public DrawableObject
{
private:
	ConstantBuffer<float4> m_cbuffer_thickness;
	ConstantBuffer<float4> m_cbuffer_color;
	std::shared_ptr<PipelineInstance> m_instance_outline = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_Outline);
	std::shared_ptr<PipelineInstance> m_instance_preOutline = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_PreOutline);

	std::shared_ptr<Mesh> m_mesh;

private:

	void _draw(const float4x4& matrix) override;

public:

	void setThickness(float thickness = 0.01f);
	void setColor(float3 color = float3(1.f));

	bool load(std::string meshName);

};

