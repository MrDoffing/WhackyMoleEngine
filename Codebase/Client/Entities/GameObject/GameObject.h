#pragma once
#include "Drawable.h"
#include "Identifier.h"
#include "Updatable.h"
#include "FbxLoader.h"

/* 
Base class for common features. 
 - Position, Rotation and Scale
 - Drawable (hierarchy)
 - Unique Identifier
 - Physics
 - Collisions Mesh
Inherit this class for game entities.
*/
class GameObject : public Identifier, public DrawableObject, public Updatable
{
private:

	// todo: add collision mesh

	virtual void _draw(const float4x4& matrix) override = 0;

protected:
	bool createCollisionMesh(std::shared_ptr<Mesh> mesh);
	bool createCollisionMesh(std::string fbxName);

public:
	virtual DirectX::BoundingBox getLocalBoundingBox() const override = 0;

	virtual void update(double dt) override = 0;
	virtual void updatePhysics(double dt); // Future MultiThread Implementation

	// Object Event Functions
	virtual void onCollision(void* dataPtr) = delete; // Shall input parameter with collision data
	virtual void onDestruction(); // If manually deconstructed by another system
		
	GameObject();
};

