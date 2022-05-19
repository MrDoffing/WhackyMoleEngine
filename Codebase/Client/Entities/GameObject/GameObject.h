#pragma once
#include "Drawable.h"
#include "Identifier.h"
#include "Updatable.h"
#include "FbxLoader.h"
#include "SceneItem.h"
#include "Taggable.h"
#include "PhysicsObject.h"
#include "NetworkObjectIdentifier.h"

/* 
Base class for common features. 
 - Position, Rotation and Scale
 - Drawable (hierarchy)
 - Unique Identifier
 - Physics
 - Collisions Mesh
 - Network Syncing
Inherit this class for game entities.
*/
class GameObject : public Identifier, public DrawableObject, public Updatable, public SceneItem, public Taggable, public PhysicsObject, public NetworkObjectIdentifier
{
private:
	bool m_markedForDeletion = false;
	virtual void _draw(const float4x4& matrix) override = 0;

	virtual void onMessage(int type, sf::Packet& message) override;

protected:

public:
	virtual ~GameObject() {};
	virtual DirectX::BoundingBox getLocalBoundingBox() const override = 0;

	virtual void update(double dt) override;

	void draw() override;
	void draw(const float4x4& matrix) override;

	virtual bool isMarkedForDeletion() const;
	virtual void markForDeletion();

	virtual void setPosition(float3 position) override;
	virtual void setRotation(DirectX::SimpleMath::Quaternion rotation) override;
	virtual void setScale(float3 scale) override;

	// Object Event Functions
	virtual void onDestruction(); // If manually deconstructed by another system
	virtual void onInitilization(); // called after linked to scene
		
	GameObject(ClassID classID, PhysicsType type);
};

