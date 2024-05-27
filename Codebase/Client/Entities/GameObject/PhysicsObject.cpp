#include "pch.h"
#include "PhysicsObject.h"
#include "Physics.h"

const physx::PxFilterData PhysicsObject::DefaultFilter = physx::PxFilterData(FilterGroups::ALL, 0, 0, 0);

void PhysicsObject::attachSphere(float3 localPos, DirectX::SimpleMath::Quaternion localRot, float radius, float3 material, bool queryShape, bool simulation, bool isTriggerShape, physx::PxFilterData filterData, physx::PxFilterData queryFilterData)
{
	if (m_actor == nullptr)
		return;
	physx::PxShape* shape = Physics::get()->createSphere(radius, material);
	physx::PxVec3 pxLocalPos(localPos.x, localPos.y, localPos.z);
	physx::PxQuat pxLocalRotation(localRot.x, localRot.y, localRot.z, localRot.w);
	physx::PxTransform pxLocalTran(pxLocalPos, pxLocalRotation);
	shape->setLocalPose(pxLocalTran);
	shape->setFlag(physx::PxShapeFlag::eSCENE_QUERY_SHAPE, queryShape);
	shape->setFlag(physx::PxShapeFlag::eSIMULATION_SHAPE, simulation);
	if (isTriggerShape) {
		shape->setFlag(physx::PxShapeFlag::eSIMULATION_SHAPE, false); // trigger shapes cant be simulation shapes simultainously
		shape->setFlag(physx::PxShapeFlag::eTRIGGER_SHAPE, true);
	}
	shape->setSimulationFilterData(filterData);
	shape->setQueryFilterData(queryFilterData);

	m_actor->attachShape(*shape);
	shape->release();
}



void PhysicsObject::attachCapsule(float3 localPos, DirectX::SimpleMath::Quaternion localRot, float radius, float halfHeight, float3 material, physx::PxFilterData filterData, physx::PxFilterData queryFilterData, bool isTriggerShape)
{
	if (m_actor == nullptr)
		return;
	physx::PxShape* shape = Physics::get()->createCapsule(radius, halfHeight, material);
	physx::PxVec3 pxLocalPos(localPos.x, localPos.y, localPos.z);
	physx::PxQuat pxLocalRotation(localRot.x, localRot.y, localRot.z, localRot.w);
	physx::PxTransform pxLocalTran(pxLocalPos, pxLocalRotation);
	if (isTriggerShape) {
		shape->setFlag(physx::PxShapeFlag::eSIMULATION_SHAPE, false);
		shape->setFlag(physx::PxShapeFlag::eTRIGGER_SHAPE, true);
	}
	shape->setLocalPose(pxLocalTran);
	shape->setSimulationFilterData(filterData);
	shape->setQueryFilterData(queryFilterData);

	m_actor->attachShape(*shape);
	shape->release();
}

void PhysicsObject::attachBox(float3 localPos, DirectX::SimpleMath::Quaternion localRot, float3 halfWidths, float3 material, physx::PxFilterData filterData, physx::PxFilterData queryFilterData)
{
	if (m_actor == nullptr)
		return;
	physx::PxShape* shape = Physics::get()->createBox(halfWidths, material);

	physx::PxVec3 pxLocalPos(localPos.x, localPos.y, localPos.z);
	physx::PxQuat pxLocalRotation(localRot.x, localRot.y, localRot.z, localRot.w);
	physx::PxTransform pxLocalTran(pxLocalPos, pxLocalRotation);

	shape->setLocalPose(pxLocalTran);
	shape->setSimulationFilterData(filterData);
	shape->setQueryFilterData(queryFilterData);

	m_actor->attachShape(*shape);
	shape->release();
}

void PhysicsObject::attachPlane(float3 localPos, DirectX::SimpleMath::Quaternion localRot, float4 planeDef, float3 material, physx::PxFilterData filterData, physx::PxFilterData queryFilterData)
{
	if (m_actor == nullptr)
		return;
	physx::PxShape* shape = Physics::get()->createPlane(planeDef, material);

	physx::PxVec3 pxLocalPos(localPos.x, localPos.y, localPos.z);
	physx::PxQuat pxLocalRotation(localRot.x, localRot.y, localRot.z, localRot.w);
	physx::PxTransform pxLocalTran(pxLocalPos, pxLocalRotation);

	shape->setLocalPose(pxLocalTran);
	shape->setSimulationFilterData(filterData);
	shape->setQueryFilterData(queryFilterData);

	m_actor->attachShape(*shape);
	shape->release();
}

void PhysicsObject::attachTriangulatedShape(float3 localPos, DirectX::SimpleMath::Quaternion localRot, const std::vector<float3>& vertexData, float3 material, float3 scale)
{
	if (m_actor == nullptr)
		return;
	physx::PxShape* shape = Physics::get()->createTriangulatedShape(vertexData, material, scale);

	physx::PxVec3 pxLocalPos(localPos.x, localPos.y, localPos.z);
	physx::PxQuat pxLocalRotation(localRot.x, localRot.y, localRot.z, localRot.w);
	physx::PxTransform pxLocalTran(pxLocalPos, pxLocalRotation);

	shape->setLocalPose(pxLocalTran);

	m_actor->attachShape(*shape);
	shape->release();
}

float3 PhysicsObject::getActorPosition() const
{
	if (m_actor == nullptr)
		return float3::Zero;
	physx::PxTransform transform = m_actor->getGlobalPose();
	physx::PxVec3 position = transform.p;
	return float3(position.x, position.y, position.z);
}

DirectX::SimpleMath::Quaternion PhysicsObject::getActorRotation() const
{
	if (m_actor == nullptr)
		return Quaternion::Identity;
	physx::PxTransform transform = m_actor->getGlobalPose();
	physx::PxQuat pxQuat = transform.q;
	DirectX::SimpleMath::Quaternion quat(pxQuat.x, pxQuat.y, pxQuat.z, pxQuat.w);
	return quat;
}

void PhysicsObject::setActorPosition(float3 position)
{
	if (m_actor == nullptr)
		return;
	physx::PxVec3 pxPos(position.x, position.y, position.z);
	physx::PxTransform transform = m_actor->getGlobalPose();
	transform.p = pxPos;
	m_actor->setGlobalPose(transform);
}

void PhysicsObject::setActorRotation(DirectX::SimpleMath::Quaternion rotation)
{
	if (m_actor == nullptr)
		return;
	physx::PxQuat pxQuat(rotation.x, rotation.y, rotation.z, rotation.w);
	physx::PxTransform transform = m_actor->getGlobalPose();
	transform.q = pxQuat;
	m_actor->setGlobalPose(physx::PxTransform(transform));
}

void PhysicsObject::setActorScale(float scale)
{
	if (m_actor == nullptr)
		return;
	float tempScale = scale;
	scale = scale / m_scale;
	m_scale = tempScale;

	physx::PxScaleRigidActor(*m_actor, scale, false);
}

void PhysicsObject::setActorName(std::string name)
{
	if (m_actor == nullptr)
		return;
	m_actor->setName(name.c_str());
}

physx::PxRigidActor* PhysicsObject::getActor() const
{
	return m_actor;
}

physx::PxRigidDynamic* PhysicsObject::getRigidBody() const
{
	return static_cast<physx::PxRigidDynamic*>(m_actor);
}

void PhysicsObject::destroyActor()
{
	Physics::get()->removeActor(m_actor);

	if (m_actor != nullptr && m_actor->isReleasable())
	{
		m_actor->release();
		m_actor = nullptr;
	}
}

void PhysicsObject::addForce(float3 force)
{
	addForce(force, physx::PxForceMode::eIMPULSE);
}

void PhysicsObject::addForce(float3 force, physx::PxForceMode::Enum mode)
{
	if (m_actor == nullptr)
		return;
	if (m_actor->getType() == physx::PxActorType::Enum::eRIGID_DYNAMIC && m_physicsActive)
	{
		physx::PxVec3 pxForce(force.x, force.y, force.z);
		static_cast<physx::PxRigidDynamic*>(m_actor)->addForce(pxForce, mode);
	}
}

void PhysicsObject::addTorque(float3 tourque)
{
	if (m_actor == nullptr)
		return;
	if (m_actor->getType() == physx::PxActorType::Enum::eRIGID_DYNAMIC && m_physicsActive)
	{
		physx::PxVec3 pxTourque(tourque.x, tourque.y, tourque.z);
		static_cast<physx::PxRigidDynamic*>(m_actor)->addTorque(pxTourque, physx::PxForceMode::eIMPULSE);
	}
}

void PhysicsObject::setMass(float mass)
{
	if (m_actor == nullptr)
		return;
	if (m_actor->getType() == physx::PxActorType::Enum::eRIGID_DYNAMIC)
		static_cast<physx::PxRigidDynamic*>(m_actor)->setMass(mass);
}

// Function will  return a negative value if the object dosent have mass
// or the object is static.
float PhysicsObject::getMass() const
{
	float mass = -1.f;
	if (m_actor == nullptr)
		return mass;
	if (m_actor->getType() == physx::PxActorType::Enum::eRIGID_DYNAMIC)
		mass = static_cast<physx::PxRigidDynamic*>(m_actor)->getMass();

	return mass;
}

void PhysicsObject::physicsActive(bool active)
{
	if (m_actor == nullptr)
		return;

	m_physicsActive = active;

	if (active) {
		m_actor->setActorFlag(physx::PxActorFlag::Enum::eDISABLE_SIMULATION, false);
		getRigidBody()->wakeUp(); // is sleeping after enabling simulation.
	}
	else {
		m_actor->setActorFlag(physx::PxActorFlag::Enum::eDISABLE_SIMULATION, true);
	}
}

bool PhysicsObject::isPhysicsActive() const
{
	return m_physicsActive;
}

PhysicsObject::PhysicsObject(PhysicsType type, GameObject* gameObject)
{
	physx::PxPhysics* physicsBase = Physics::get()->getPhysicsBase();

	bool initActor = true;
	if (type == PhysicsType::Dynamic)
	{
		m_actor = physicsBase->createRigidDynamic(physx::PxTransform(0.0f, 0.0f, 0.0f));
		static_cast<physx::PxRigidDynamic*>(m_actor)->setSleepThreshold(0.1f);
	}
	else if (type == PhysicsType::Kinematic) {
		m_actor = physicsBase->createRigidDynamic(physx::PxTransform(0.0f, 0.0f, 0.0f));
		static_cast<physx::PxRigidDynamic*>(m_actor)->setSleepThreshold(0.1f);
		static_cast<physx::PxRigidDynamic*>(m_actor)->setRigidBodyFlag(physx::PxRigidBodyFlag::eKINEMATIC, true);
	}
	else if (type == PhysicsType::Static) {
		m_actor = physicsBase->createRigidStatic(physx::PxTransform(0.0f, 0.0f, 0.0f));
	}
	else { // if == None
		initActor = false;
	}

	if (initActor) {
		m_actor->userData = gameObject;
		Physics::get()->addActor(m_actor);
	}
}

PhysicsObject::~PhysicsObject()
{
	destroyActor();
}
