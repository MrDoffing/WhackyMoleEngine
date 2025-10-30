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
				detachPlayer();

			if (m_playerAttached)
			{
				player.setPosition(m_drillRocket->getPosition() - m_drillRocket->getForward() * 0.08 );
				Quaternion playerRot = player.getRotation();

				m_drillRocket->setRotation(playerRot);
			}

			if (!m_drillRocket->isActive())
			{
				detachPlayer();
				stop();
			}
		}
	}
}



void DrillRocketThrower::attachPlayer()
{
	m_playerAttached = true;
	m_blockMovement = true;
}

void DrillRocketThrower::detachPlayer()
{
	m_playerAttached = false;
	m_blockMovement = false;
}

void DrillRocketThrower::init(ClientID clientIdOwner)
{
	m_owner = clientIdOwner;
}

DirectX::BoundingBox DrillRocketThrower::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void DrillRocketThrower::onRemove()
{
	markForDeletion();
}



DrillRocketThrower::DrillRocketThrower() : 
	PowerupItem(PowerupType::Drill), 
	GameObject(Identifier::GetClassID<DrillRocketThrower>(), PhysicsType::None)
{

}

DrillRocketThrower::~DrillRocketThrower()
{

}



void DrillRocketThrower::fire()
{
	PlayerClient& player = getScene()->getPlayer();

	{
		const std::vector<std::shared_ptr<PowerupItem>>& powerups = *getScene()->getGameObjects<PowerupItem>();
		for (int i = 0; i < powerups.size(); i++)
		{
			if (powerups[i]->getPowerupType() == PowerupType::Drill)
			{
				std::shared_ptr<DrillRocketThrower> drillRocketThrower = std::static_pointer_cast<DrillRocketThrower>(powerups[i]);

				if (drillRocketThrower->m_owner == m_owner && drillRocketThrower->playerAttachedToRocket())
					std::static_pointer_cast<DrillRocketThrower>(powerups[i])->detachPlayer();
			}
		}
	}

	float3 drillRocketPos = getPosition() - player.getForward() * 0.08f;
	std::shared_ptr<GameObject> drillRocketPtr = getScene()->createNetworkGameObject(Scene::NetworkClass::NOT_drillRocket, drillRocketPos);
	
	m_drillRocket = std::static_pointer_cast<DrillRocket>(drillRocketPtr);
	m_drillRocket->init(m_owner);
	m_drillRocket->setRotation(getRotation());
	m_drillRocket->setPosition(drillRocketPos);

	m_drillRocket->activate();
	attachPlayer();
	m_fired = true;

	const std::vector<std::shared_ptr<DepositStation>>& stations = *getScene()->getGameObjects<DepositStation>();
	for (int i = 0; i < stations.size(); i++)
	{
		MoveDepositStation ev;
		ev.stationId = stations[i]->getStationId();
		ev.dispatch();
	}
}

bool DrillRocketThrower::playerAttachedToRocket()
{
	return m_playerAttached;
}



