#pragma once
#include "Mesh.h"
#include "Drawable.h"

/* 
Simple instance for rendering unspecified models.
Need to fill pipeline instance with mesh buffers to draw.
*/
struct QuickInstance : public DrawableObject {
	ConstantBuffer<float4> m_cbuffer_color; // color buffer
	std::shared_ptr<PipelineInstance> m_pipeInstance; // rendering request
	void _draw(const float4x4& matrix) override;
	QuickInstance();
};

/* Holds several gameobjects and renders them with specified mesh */
struct QuickDrawBatch {
private:
	std::string name; // name of fbx file
	std::shared_ptr<Mesh> mesh; // shared mesh resource
	std::vector<std::shared_ptr<QuickInstance>> instances; // rendering instances
	size_t drawCalls = 0;
public:
	bool load(std::string fbxName);
	void add(float3 position, float3 rotation, float3 scale, float3 color);
	void draw();
	bool operator==(const std::string& str) const;
};

