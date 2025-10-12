#include "pch.h"
#include "DrillRocketThrower.h"
#include "ErrorLogger.h"
#include "Scene.h"
#include "IOHandler.h"
#include "Controls.h"
#include "DepositStation.h"


void DrillRocketThrower::_draw(const float4x4& matrix)
{
}

void DrillRocketThrower::_update(float dt)
{
	PlayerClient& player = getScene()->getPlayer();

	if (m_owner == player.getClientId())
	{
		setPosition(player.getPosition());
		setRotation(player.getRotation());
		setScale(player.getScale());

		if (isActivated() && !m_fired)
		{
			fire();
		}

		if (m_drillRocket)
		{
			if (Controls::controlDown(Controls::JUMP))
			{
				m_playerAttached = false;
				m_blockMovement = false;
			}

			if (m_playerAttached)
			{
				player.setPosition(m_drillRocket->getPosition() - m_drillRocket->getForward());
				Quaternion playerRot = player.getRotation();

				m_drillRocket->setRotation(playerRot);
			}

			if (!m_drillRocket->isActive())
			{
				m_playerAttached = false;
				m_blockMovement = false;

				stop();
			}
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
	
	m_drillRocket = std::static_pointer_cast<DrillRocket>(drillRocketPtr);
	m_drillRocket->init(m_owner);
	m_drillRocket->setRotation(getRotation());
	m_drillRocket->setPosition(drillRocketPos);

	float3 throwVec = getForward() + float3(0.0f, 0.4f, 0.0f);
	throwVec.Normalize();

	m_drillRocket->activate();
	m_fired = true;
	m_blockMovement = true;
	m_playerAttached = true;

	const std::vector<std::shared_ptr<DepositStation>>& stations = *getScene()->getGameObjects<DepositStation>();
	for (int i = 0; i < stations.size(); i++)
	{
		MoveDepositStation ev;
		ev.stationId = stations[i]->getStationId();
		ev.dispatch();
	}
}



