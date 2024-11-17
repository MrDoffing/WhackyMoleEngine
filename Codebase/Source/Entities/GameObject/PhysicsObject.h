#pragma once

class GameObject;

enum PhysicsType
{
	None,
	Dynamic,
	Static,
	Kinematic
};

class PhysicsObject
{
private:
	bool m_physicsActive = true;
	physx::PxRigidActor* m_actor = nullptr;

	float m_scale = 1.0f;

	static const physx::PxFilterData DefaultFilter; // collides with everything

protected:
	/*
	 @param queryShape Enable query type physics, such as ray casting. Character controller interacts using this instead of simulations, so set this to false to disable obj vs player collisions
	 @param simulation Enable simulation type physics.
	 */
	void attachSphere(float3 localPos, DirectX::SimpleMath::Quaternion localRot, float radius, float3 material, bool queryShape = true, bool simulation = true, bool isTriggerShape = false, physx::PxFilterData filterData = DefaultFilter, physx::PxFilterData queryFilterData = DefaultFilter);
	void attachCapsule(float3 localPos, DirectX::SimpleMath::Quaternion localRot, float radius, float halfHeight, float3 material, physx::PxFilterData filterData = DefaultFilter, physx::PxFilterData queryFilterData = DefaultFilter, bool isTriggerShape = false);
	void attachBox(float3 localPos, DirectX::SimpleMath::Quaternion localRot, float3 halfWidths, float3 material, physx::PxFilterData filterData = DefaultFilter, physx::PxFilterData queryFilterData = DefaultFilter);
	void attachPlane(float3 localPos, DirectX::SimpleMath::Quaternion localRot, float4 planeDef, float3 material, physx::PxFilterData filterData = DefaultFilter, physx::PxFilterData queryFilterData = DefaultFilter);
	
	//void attachConvexShape(float3 localPos, float3 localRot, std::shared_ptr<Mesh> mesh, float3 material, float3 scale = float3(1.0f, 1.0f, 1.0f));
	void attachTriangulatedShape(float3 localPos, DirectX::SimpleMath::Quaternion localRot, const std::vector<float3>& vertexData, float3 material, float3 scale = float3(1.0f, 1.0f, 1.0f));

	float3 getActorPosition() const;
	DirectX::SimpleMath::Quaternion getActorRotation() const;
	void setActorPosition(float3 position);
	void setActorRotation(DirectX::SimpleMath::Quaternion rotation);
	void setActorScale(float scale);
	void setActorName(std::string name);

	physx::PxRigidActor* getActor() const;
	physx::PxRigidDynamic* getRigidBody() const;
	void destroyActor();

public:

	virtual void addForce(float3 force);
	virtual void addForce(float3 force, physx::PxForceMode::Enum mode);
	virtual void addTorque(float3 tourque);
	virtual void setMass(float mass);
	virtual float getMass() const;
	void physicsActive(bool active);
	bool isPhysicsActive() const;

	PhysicsObject(PhysicsType type, GameObject* gameObject);
	~PhysicsObject();
};

