#pragma once
#include "Mesh.h"
#include "Drawable.h"

/* 
Simple instance for rendering unspecified models.
Need to fill pipeline instance with mesh buffers to draw.
*/
struct DebugModelInstance : public DrawableObject {
	ConstantBuffer<float4> m_cbuffer_color; // color buffer
	std::shared_ptr<PipelineInstance> m_pipeInstance; // rendering request
	void _draw(const float4x4& matrix) override;
	DebugModelInstance();
};

/* Holds several gameobjects and renders them with specified mesh */
struct DebugDrawModelBatch {
private:
	std::string name; // name of fbx file
	std::shared_ptr<Mesh> mesh; // shared mesh resource
	std::vector<std::shared_ptr<DebugModelInstance>> instances; // rendering instances
	size_t drawCalls = 0;
public:
	bool load(std::string fbxName);
	void add(float3 position, float3 rotation, float3 scale, float3 color);
	void draw();
	bool operator==(const std::string& str) const;
};

/* Manages line draw calls */
class DebugDrawLineBatch {
private:
	struct LineBuffer {
		float3 position;
		float3 color;
	};
	VertexBuffer<LineBuffer> m_cbuffer_lines;
	std::shared_ptr<PipelineInstance> m_pipeInstance = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_LineBatch);
	size_t m_lineCount = 0; // current line calls this frame (resets every frame)
public:
	void add(float3 startPosition, float3 endPosition, float3 color);
	void draw();
};

