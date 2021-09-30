#pragma once
#include "Drawable.h"
#include "Identifier.h"
#include "FbxLoader.h"

/* 
Base class for common features. 
 - Position, Rotation and Scale
 - Drawable (hierarchy)
 - Unique Identifier
 - Model
 - Physics
 - Collisions
Inherit this class for game entities.
*/
class GameObject : public Identifier, public DrawableObject
{
private:
	std::shared_ptr<Mesh> m_mesh;
	std::shared_ptr<PipelineInstance> m_pipelineInstance;
	ConstantBuffer<float4> m_cbuffer_color;

	void createPipelineInstance();

	virtual void _draw(const float4x4& matrix);
	virtual void _drawShadow(const float4x4& matrix);
public:
	virtual DirectX::BoundingBox getLocalBoundingBox() const;
	void setColor(float3 color);
	float3 getColor() const;

	bool load(std::string fbxName);

	virtual void update(double dt);
	virtual void updatePhysics(double dt); // Future MultiThread Implementation

	// Object Event Functions
	virtual void onCollision(void* dataPtr) = delete; // Shall input parameter with collision data
	virtual void onDestruction(); // If manually deconstructed by another system
		
	GameObject();
};

