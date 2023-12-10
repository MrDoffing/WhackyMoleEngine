#pragma once
#include "Drawable.h"
#include "Identifier.h"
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
class GameObject : public Identifier, public DrawableObject, public SceneItem, public Taggable, public PhysicsObject, public NetworkObjectIdentifier
{
private:
	friend class Scene;
	bool m_markedForDeletion = false;
	bool m_updateOctree = true; // lets scene class know this object need to update its octree item.
	virtual void _draw(const float4x4& matrix) override = 0;
	virtual void _update(double dt) {};

	virtual void onInternalMessage(int type, DataStream& message) override;
	virtual void onExternalMessage(int type, NetworkID networkId_sender, DataStream& message) override;

	virtual void read_sceneNode_internal(std::ifstream& file) {}
	virtual void write_sceneNode_internal(std::ofstream& file) {}

	void onTransformChange() override;
	virtual void _onTransformChange() {}

protected:

public:
	virtual ~GameObject() {};
	virtual DirectX::BoundingBox getLocalBoundingBox() const override = 0;

	virtual void update(double dt);

	virtual bool isMarkedForDeletion() const;
	virtual void markForDeletion();

	virtual void setPosition(float3 position) override;
	virtual void setRotation(DirectX::SimpleMath::Quaternion rotation) override;
	virtual void setScale(float3 scale) override;

	// Object Event Functions
	virtual void onDestruction(); // If manually deconstructed by another system
	virtual void onInitilization(); // called after linked to scene

	virtual void imgui_edit();

	bool raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal, float4x4 matrix);
	virtual bool raycast_localSpace(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal) { return false; }
	bool raycast_objectSpace(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal);
	bool raycast_worldSpace(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal);

	void read_sceneNode(std::ifstream& file);
	void write_sceneNode(std::ofstream& file);

	GameObject(ClassID classID, PhysicsType type);
};

