#pragma once
#include "Drawable.h"
#include "PipelineState.h"
#include "Mesh.h"

class ObjectOutline : public DrawableObject, public RenderBase
{
public:
	struct OutlineRequest : public RenderBase {
		bool m_filled = false;
		bool m_hideBehindDepth = false;
		ConstantBuffer<float4> m_cbuffer_thickness;
		ConstantBuffer<float4> m_cbuffer_color;
		std::shared_ptr<Mesh> m_mesh;
		PipelineInstance m_instance_outline = PipelineInstance(PipelineStateIdentifier::State_Outline_DepthOn);
		PipelineInstance m_instance_preOutline = PipelineInstance(PipelineStateIdentifier::State_PreOutline_Filled);
		OutlineRequest() {
			m_cbuffer_thickness.x = 0.005f;
			m_cbuffer_color.set(float4(1.f));
		}
	};
private:
	std::shared_ptr<OutlineRequest> m_request = std::make_shared<OutlineRequest>();

private:
	void _draw(const float4x4& matrix) override;

public:

	void setThickness(float thickness = 0.01f);
	float getThickness() const;
	void setColor(float3 color = float3(1.f));
	float3 getColor() const;

	void setFilledState(bool state);
	bool isFilled() const;
	void hideBehindDepth(bool state);
	bool isHidingBehindDepth() const;

	bool load(std::string meshName);

};

