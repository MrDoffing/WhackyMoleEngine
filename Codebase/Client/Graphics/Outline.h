#pragma once
#include "PipelineState.h"
#include "Mesh.h"
#include "AnimatedModel.h"

class OutlineRequest : public RenderBase {
public:
	enum OutlineMeshType {
		OMT_Mesh,
		OMT_Animated
	};
private:
	OutlineMeshType m_meshType = OMT_Mesh;
	bool m_filled = false;
	bool m_hideBehindDepth = false;
	ConstantBuffer<float4> m_cbuffer_thickness;
	ConstantBuffer<float4> m_cbuffer_color;
	std::shared_ptr<Mesh> m_mesh;
	std::shared_ptr<AnimatedModel> m_animatedMesh;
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
	void setMesh(std::shared_ptr<AnimatedModel> animatedMesh);
	OutlineMeshType getMeshType() const;

	void fillPipelineInstances_mesh(Microsoft::WRL::ComPtr<ID3D11Buffer> worldMatrix);
	void fillPipelineInstances_animation(Microsoft::WRL::ComPtr<ID3D11Buffer> worldMatrix, ConstantBuffer<AnimatedModel::BoneBuffer> cbuffer_boneMatrices);
	PipelineInstance& getPipelineInstance_preOutline();
	PipelineInstance& getPipelineInstance_outline();

	OutlineRequest();
};

