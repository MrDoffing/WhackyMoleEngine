#pragma once
#include "Drawable.h"
#include "Identifier.h"

class GameObject : public Identifier, public DrawableObject
{
private:
	virtual void _draw(const float4x4& matrix);
	virtual void _drawShadow(const float4x4& matrix);

public:
	virtual DirectX::BoundingBox getLocalBoundingBox() const;

	virtual void update(double dt);
	virtual void updatePhysics(double dt); // Future MultiThread Implementation

	// Object Event Functions
	virtual void onCollision(void* dataPtr) = delete; // Shall input parameter with collision data
	virtual void onDestruction(); // If manually deconstructed by another system

	GameObject();
};

