#pragma once
#include "Drawable.h"
#include "Identifier.h"
#include "Updatable.h"
#include "FbxLoader.h"
#include "SceneItem.h"
#include "Taggable.h"
#include "PhysicsObject.h"
#include "Animation3D.h"

/* 
Base class for common features. 
 - Position, Rotation and Scale
 - Drawable (hierarchy)
 - Unique Identifier
 - Physics
 - Collisions Mesh
Inherit this class for game entities.
*/
class GameObject : public Identifier, public DrawableObject, public Updatable, public SceneItem, public Taggable, public PhysicsObject
{
private:
	Animation3D m_animation;
	bool m_markedForDeletion = false;
	virtual void _draw(const float4x4& matrix) override = 0;
	virtual void _update(double dt);

protected:

public:
	virtual ~GameObject() {};
	virtual DirectX::BoundingBox getLocalBoundingBox() const override = 0;
	Animation3D& getAnimation();
	const Animation3D& getAnimation() const;

	void update(double dt) override;

	void draw() override;
	void draw(const float4x4& matrix) override;

	virtual bool isMarkedForDeletion() const;
	virtual void markForDeletion();

	virtual void setPosition(float3 position) override;
	virtual void setRotation(DirectX::SimpleMath::Quaternion rotation) override;
	virtual void setScale(float3 scale) override;

	// Object Event Functions
	virtual void onDestruction(); // If manually deconstructed by another system
		
	GameObject(ClassID classID, PhysicsType type);
};

