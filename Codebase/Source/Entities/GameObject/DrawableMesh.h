#pragma once
#include "Drawable.h"
#include "FbxLoader.h"
#include "Outline.h"
#include "MeshRepository.h"
#include "Color.h"

class DrawableMesh : public DrawableObject
{
public:
	enum RenderingSpace {
		ViewSpace = (1 << 0),
		WorldSpace = (1 << 1),
		ScanningSpace = (1 << 2)
	};
private:
	std::shared_ptr<PipelineInstance> m_instance_scanning = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_ModelScanning);
	std::shared_ptr<PipelineInstance> m_instance_view = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_ModelInViewspace);
	std::shared_ptr<PipelineInstance> m_instance = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_Model);
	std::shared_ptr<OutlineRequest> m_request = std::make_shared<OutlineRequest>();
	bool m_renderOutline = false;
	UINT m_renderingSpace = WorldSpace;

	std::string m_fbxName = "";
	Resource<Mesh> m_meshResource;
	ConstantBuffer<float4> m_cbuffer_color;

	void _draw(const float4x4& matrix) override;

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;	
	void setColor(Color color);
	void setColorRGB(Color color);
	void setColorAlpha(float alpha);
	Color getColor() const;
	Mesh* getMesh() const;
	std::string getMeshName() const;
	/*
	* Sets mesh to given parameter.
	* Prefer to use load() instead of this!
	*/
	//void setMesh(std::shared_ptr<Mesh> mesh);

	/*
	Defines what space the geometry will be drawn in.
	Use enum DrawableMesh::RenderingSpace to set space.
	RenderingSpace is default set to WorldSpace.
	*/
	void setRenderingSpace(UINT space);

	std::shared_ptr<OutlineRequest> getOutline();
	void renderOutline(bool state);

	/*
	Raycast against model in world space.
	Returns true if ray collided with any triangles.
	Parameter 'distance' defines the ray length and will also be overwritten by the rays collision distance.
	Parameters 'intersectionPosition' and 'intersectionNormal' will be overwritten by the rays intersection point and normal of collision surface.
	*/
	bool raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal);
	// Can use parent's worldmatrix, without having to set children to the same position
	bool raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal, float4x4 parentMatrix);

	bool load(std::string fbxName);

	DrawableMesh();
};