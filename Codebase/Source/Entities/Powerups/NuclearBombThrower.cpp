#include "pch.h"
#include "NuclearBombThrower.h"
#include "ErrorLogger.h"
#include "Scene.h"
#include "IOHandler.h"


void NuclearBombThrower::_draw(const float4x4& matrix)
{
}

void NuclearBombThrower::_update(float dt)
{
	PlayerClient& player = getScene()->getPlayer();

	if (m_owner == player.getClientId())
	{
		setPosition(player.getCenterPosition());
		setRotation(player.getRotation());
		setScale(player.getScale());

		if (isActivated())
		{
			throwBomb();
			stop();
		}
	}
}



void NuclearBombThrower::init(ClientID clientIdOwner)
{
	m_owner = clientIdOwner;
}

DirectX::BoundingBox NuclearBombThrower::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void NuclearBombThrower::onRemove()
{
	markForDeletion();
}



NuclearBombThrower::NuclearBombThrower() : 
	PowerupItem(PowerupType::Nuke),
	GameObject(Identifier::GetClassID<NuclearBombThrower>(), PhysicsType::None)
{
}

NuclearBombThrower::~NuclearBombThrower()
{
}



void NuclearBombThrower::throwBomb()
{
	float3 nukePos = getPosition();
	std::shared_ptr<GameObject> nukePtr = getScene()->createNetworkGameObject(Scene::NetworkClass::NOT_Nuke, nukePos);
	NuclearBomb* heldNukePtr = static_cast<NuclearBomb*>(nukePtr.get());
	heldNukePtr->init(m_owner);

	heldNukePtr->setRotation(getRotation());
	heldNukePtr->setPosition(nukePos);

	float3 throwVec = getForward() + float3(0.0f, 0.4f, 0.0f);
	throwVec.Normalize();

	heldNukePtr->physicsActive(true);
	heldNukePtr->setHeld(false);
	heldNukePtr->addForce(throwVec * 500.0f);
	heldNukePtr->ignite();
}
