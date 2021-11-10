#pragma once
#include "Drawable.h"
#include "FbxLoader.h"
#include "PipelineState.h"

class DrawableViewspaceMesh : public DrawableObject
{
private:
	std::shared_ptr<PipelineInstance> m_instance = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_ModelInViewspace);

	std::string m_fbxName = "";
	std::shared_ptr<Mesh> m_mesh;
	ConstantBuffer<float4> m_cbuffer_color;

private:
	void _draw(const float4x4& matrix) override;
public:
	DirectX::BoundingBox getLocalBoundingBox() const override;
	void setColor(float3 color);
	float3 getColor() const;
	std::shared_ptr<Mesh> getMesh() const;
	std::string getMeshName() const;

	bool load(std::string fbxName);
};

