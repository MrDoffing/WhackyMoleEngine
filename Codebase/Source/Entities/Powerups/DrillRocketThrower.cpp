#include "pch.h"
#include "DrillRocketThrower.h"
#include "ErrorLogger.h"
#include "Scene.h"
#include "Graphics.h"
#include "IOHandler.h"


void DrillRocketThrower::_draw(const float4x4& matrix)
{
}

void DrillRocketThrower::init(ClientID clientIdOwner)
{
	m_owner = clientIdOwner;
}



DrillRocketThrower::DrillRocketThrower() : GameObject(Identifier::GetClassID<DrillRocketThrower>(), PhysicsType::None)
{

}

DrillRocketThrower::~DrillRocketThrower()
{

}

void DrillRocketThrower::update(double dt)
{
}

DirectX::BoundingBox DrillRocketThrower::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}



void DrillRocketThrower::fire()
{
	float3 drillRocketPos = getPosition() + getUp() * -0.12f;
	std::shared_ptr<GameObject> drillRocketPtr = getScene()->createNetworkGameObject(Scene::NetworkClass::NOT_drillRocket, drillRocketPos);
	DrillRocket* heldDrillRocketPtr = static_cast<DrillRocket*>(drillRocketPtr.get());
	heldDrillRocketPtr->init(m_owner);

	//float3 f = getForward();
	//ErrorLogger::logWarning("(" + std::to_string(f.x) + ", " + std::to_string(f.y) + ", " + std::to_string(f.z) + ")");
	heldDrillRocketPtr->setRotation(getRotation());
	heldDrillRocketPtr->setPosition(drillRocketPos);

	float3 throwVec = getForward() + float3(0.0f, 0.4f, 0.0f);
	throwVec.Normalize();

	heldDrillRocketPtr->activate();
}



