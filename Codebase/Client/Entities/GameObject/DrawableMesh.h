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
	std::shared_ptr<Mesh> getMesh() const;

	/*
	Raycast against model in world space.
	Returns true if ray collided with any triangles.
	Parameter 'distance' defines the ray length and will also be overwritten by the rays collision distance.
	Parameters 'intersectionPosition' and 'intersectionNormal' will be overwritten by the rays intersection point and normal of collision surface.
	*/
	bool raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal);

	bool load(std::string fbxName);

	DrawableMesh();

	std::shared_ptr<Mesh> getMesh();

};