#include "DrawableMesh.h"
#pragma once

class DebugDrawMagneticField 
{
private:
	std::string m_name; // name of fbx file
	Resource<Mesh> m_meshResource; // shared mesh resource
	struct InstanceBuffer 
	{
		float4x4 worldMatrix;
		float4x4 invTraWorldMatrix;
		float3 color;
		float padding;
	};
	VertexBuffer<InstanceBuffer> m_vbuffer_instancing;
	std::shared_ptr<PipelineInstancingInstance> m_pipeInstance_instancing = std::make_shared<PipelineInstancingInstance>(PipelineStateIdentifier::State_MagneticField);

	size_t drawCalls = 0;
public:
	std::string getMeshName() const;
	size_t getCapacity() const;

	bool load(std::string fbxName);
	void add(float3 position, DirectX::SimpleMath::Quaternion rotation, float3 scale, float3 color);
	void add(const float4x4& worldMatrix, float3 color);
	void draw();
	bool operator==(const std::string& str) const;
};

// todo: double check IA