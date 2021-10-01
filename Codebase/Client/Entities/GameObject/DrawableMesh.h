#pragma once
#include "Drawable.h"
#include "FbxLoader.h"

// MeshController
// MeshHandler
// Entity
// Object
// MeshModel
// DrawableMesh
// 

class DrawableMesh : public DrawableObject {
private:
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
};