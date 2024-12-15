#include "pch.h"
#include "DrillRocketThrower.h"
#include "ErrorLogger.h"
#include "Scene.h"
#include "IOHandler.h"



void DrillRocketThrower::_draw(const float4x4& matrix)
{
}

void DrillRocketThrower::_update(double dt)
{
	PlayerClient& player = getScene()->getPlayer();

	if (m_owner == player.getClientId())
	{
		setPosition(player.getPosition());
		setRotation(player.getRotation());
		setScale(player.getScale());

		if (isActivated())
		{
			fire();
			stop();
		}
	}
}



void DrillRocketThrower::init(ClientID clientIdOwner)
{
	m_owner = clientIdOwner;
}



DrillRocketThrower::DrillRocketThrower() : PowerupItem(PowerupType::Drill)
{

}

DrillRocketThrower::~DrillRocketThrower()
{

}



void DrillRocketThrower::fire()
{
	float3 drillRocketPos = getPosition() + getUp() * -0.12f;
	std::shared_ptr<GameObject> drillRocketPtr = getScene()->createNetworkGameObject(Scene::NetworkClass::NOT_drillRocket, drillRocketPos);
	DrillRocket* heldDrillRocketPtr = static_cast<DrillRocket*>(drillRocketPtr.get());
	heldDrillRocketPtr->init(m_owner);

	heldDrillRocketPtr->setRotation(getRotation());
	heldDrillRocketPtr->setPosition(drillRocketPos);

	float3 throwVec = getForward() + float3(0.0f, 0.4f, 0.0f);
	throwVec.Normalize();

	heldDrillRocketPtr->activate();
}



