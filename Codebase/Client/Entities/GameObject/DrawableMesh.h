#pragma once
#include "Drawable.h"
#include "FbxLoader.h"

class DrawableMesh : public DrawableObject 
{
private:
	std::string m_fbxName = "";
	std::shared_ptr<Mesh> m_mesh;
	std::shared_ptr<PipelineInstance> m_pipelineInstance;
	ConstantBuffer<float4> m_cbuffer_color;

	void createPipelineInstance();

	virtual void _draw(const float4x4& matrix) override;

public:
	virtual DirectX::BoundingBox getLocalBoundingBox() const override;
	void setColor(float3 color);
	float3 getColor() const;

	bool load(std::string fbxName);

	DrawableMesh();

	std::shared_ptr<Mesh> getMesh();

};