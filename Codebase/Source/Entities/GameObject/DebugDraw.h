#pragma once
#include "Mesh.h"
#include "MeshRepository.h"
#include "Drawable.h"
#include "Color.h"
/* Holds several gameobjects and renders them with specified mesh */
struct DebugDrawModelBatch {
private:
	std::string m_name; // name of fbx file
	Resource<Mesh> m_meshResource; // shared mesh resource
	struct ModelInstanceBuffer {
		float4x4 worldMatrix;
		float4x4 invTraWorldMatrix;
		float4 color;
	};
	VertexBuffer<ModelInstanceBuffer> m_vbuffer_instancing;
	std::shared_ptr<PipelineInstancingInstance> m_pipeInstance_instancing = std::make_shared<PipelineInstancingInstance>(PipelineStateIdentifier::State_ModelInstancing);

	size_t drawCalls = 0;
public:
	std::string getMeshName() const;
	size_t getCapacity() const;

	bool load(std::string fbxName);
	void add(float3 position, DirectX::SimpleMath::Quaternion rotation, float3 scale, Color color);
	void add(const float4x4& worldMatrix, Color color);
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
	VertexBuffer<LineBuffer> m_vbuffer_lines;
	std::shared_ptr<PipelineInstance> m_pipeInstance = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_LineBatch);
	size_t m_lineCount = 0; // current line calls this frame (resets every frame)
public:
	size_t getCapacity() const;

	void add(float3 startPosition, float3 endPosition, float3 color);
	void draw();
};

/* Manages srv draw calls */
class DebugDrawSRVs {
private:
	struct SRVInstance {
		std::shared_ptr<PipelineInstance> m_pipeInstance = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_PasteSRV);
		RenderingSection section; // LateRendering for infront, BackgroundRendering for behind deferred rendering
		ConstantBuffer<float4> m_cbuffer_screenCoords;
	};
	VertexBuffer<float4> m_vbuffer_quad; // screen quad
	std::vector<SRVInstance> m_instances;
	size_t m_calls = 0;
public:
	size_t getCapacity();

	void init();

	void addInfrontDeferred(Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> srv, float2 topLeftUV, float2 bottomRightUV);
	void addBehindDeferred(Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> srv, float2 topLeftUV, float2 bottomRightUV);
	void draw();
};
