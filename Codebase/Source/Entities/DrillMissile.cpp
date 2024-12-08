#include "pch.h"
#include "DrillMissile.h"
#include "ErrorLogger.h"
#include "Scene.h"
#include "Graphics.h"
#include "IOHandler.h"
#include "MineralShard.h"
#include "Powerup.h"
#include "Worm.h"
#include "DecorationObject.h"
#include "DrillMissile.h"


void DrillMissile::onInternalMessage(int type, DataStream& message)
{
	InternalMessage msgType = static_cast<InternalMessage>(type);
	switch (msgType)
	{
	case InternalMessage::Init: {
		ClientID clientIdOwner;
		message >> clientIdOwner;
		init(clientIdOwner);
		break;
	}
	case InternalMessage::Activate: {
		activate();
		break;
	}
	case InternalMessage::Deactivate: {
		deactivate();
		break;
	}
	case InternalMessage::Damage: {
		dealDamage();
		break;
	}
	case InternalMessage::Transform: {
		float3 position;
		Quaternion rotation;
		message >> position >> rotation;
		setPosition(position);
		setRotation(rotation);
		break;
	}
	}
}

void DrillMissile::_draw(const float4x4& matrix)
{
	//ErrorLogger::log("DrillMissile draw!");

	m_drillHead.draw(matrix);
}

bool DrillMissile::withinDamageRadius(const float3& position, float radius)
{
	bool intersects = false;

	float3 distanceVec = getPosition() - position;
	if (distanceVec.Length() <= (m_damageRadius + radius))
	{
		intersects = true;
	}

	return intersects;
}

void DrillMissile::dealDamage()
{
	Scene* scene = getScene();

	// Terrain damage
	scene->m_mc->damageSphere(getPosition(), m_terrainDamageRadius);

	// wake up mineral shards
	const std::vector<std::shared_ptr<MineralShard>>& shards = *scene->getGameObjects<MineralShard>();
	for (size_t i = 0; i < shards.size(); i++)
	{
		if (withinDamageRadius(shards[i]->getPosition(), 0.0f))
		{
			shards[i]->wakeUp();
		}
	}

	// Check for player
	PlayerClient& player = scene->getPlayer();
	if (player.getId() != m_owner && withinDamageRadius(player.getCenterPosition(), 0.5f))
	{
		//ErrorLogger::logWarning("Hitting player with laser!! " + std::to_string(player.getID()) + " " + std::to_string(m_owner));

		scene->getPlayer().dealDamage(m_damage, m_owner, NetShared::DamageType::Pickaxe, float3(0.0f, 0.0f, 0.0f));
		Graphics::getInstance()->getCamera(0).shake(0.1f, 0.3f);
	}

	{ // Check for decor
		const std::vector<std::shared_ptr<DecorationObject>>& decor = *scene->getGameObjects<DecorationObject>();
		for (int m = 0; m < decor.size(); m++)
		{
			if (withinDamageRadius(decor[m]->getPosition(), 0.2f))
			{
				decor[m]->takeDamage(true);
			}
		}
	}

	{ // Check for bot players
		const std::vector<std::shared_ptr<BotPlayer>>& botPlayers = *getScene()->getGameObjects<BotPlayer>();
		for (size_t i = 0; i < botPlayers.size(); i++)
		{
			std::shared_ptr<BotPlayer> bot = botPlayers[i];
			if (withinDamageRadius(bot->getPosition(), 0.5f))
			{
				bot->dealDamage(m_damage, m_owner, NetShared::DamageType::Pickaxe, float3(0.0f, 0.0f, 0.0f));
			}
		}
	}

	if (isHost())
	{
		// Check minerals
		const std::vector<std::shared_ptr<Mineral>>& minerals = *scene->getGameObjects<Mineral>();
		for (int i = 0; i < minerals.size(); i++)
		{
			if (withinDamageRadius(minerals[i]->getPosition(), 0.2f))
			{
				minerals[i]->takeDamage(50, CLIENT_ID_NULL);
			}
		}

		// Check Powerup boxes
		const std::vector<std::shared_ptr<PowerupBox>>& powerupBoxes = *scene->getGameObjects<PowerupBox>();
		for (int i = 0; i < powerupBoxes.size(); i++)
		{
			if (withinDamageRadius(powerupBoxes[i]->getCenterPosition(), 0.3f))
			{
				powerupBoxes[i]->takeDamage(50);
			}
		}

		// Check worms
		const std::vector<std::shared_ptr<Worm>>& worms = *scene->getGameObjects<Worm>();
		for (size_t i = 0; i < worms.size(); i++)
		{
			worms[i]->damageSphere(getPosition(), m_damageRadius, m_damage, m_owner);
		}
	}
}

void DrillMissile::updateMovement(double dt)
{
	if (isHost())
	{
		float3 curPosition = getPosition();
		curPosition += getForward() * m_speed * dt;
		setPosition(curPosition);
	}
}



void DrillMissile::init(ClientID clientIdOwner)
{
	m_owner = clientIdOwner;

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Init, NetworkMessageDestination::Clients);
		msg << clientIdOwner;
		msg.send();
	}
}



DrillMissile::DrillMissile() : GameObject(Identifier::GetClassID<DrillMissile>(), PhysicsType::None)
{
	//m_drillHead.load("DrillMissile.fbx");
	m_drillHead.load("sphere.fbx");
	m_drillHead.setScale(0.2f);
}

DrillMissile::~DrillMissile()
{
}



void DrillMissile::update(double dt)
{
	//ErrorLogger::log("DrillMissile update!");
	/*float3 pos = getPosition();
	ErrorLogger::log("DrillMissile pos: ( " + 
		std::to_string(pos.x) + ", " +
		std::to_string(pos.y) + ", " +
		std::to_string(pos.z) + " )"
	);*/

	NetworkObjectIdentifier::collectMessages();

	if (isHost())
	{
		m_lifeTime -= dt;
		if (m_lifeTime <= 0.0f)
		{
			deactivate();
		}

		if (m_syncTimer.update()) {
			bool reliable = false;
			ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Transform, NetworkMessageDestination::Clients, reliable); // not reliable
			msg << getPosition();
			msg << getRotation();
			msg.send();
		}

		if (m_damageTimer.update())
		{
			dealDamage();

			ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Damage, NetworkMessageDestination::Clients);
			msg.send();
		}
	}

	if (isIgnited)
	{
		updateMovement(dt);
	}

}

DirectX::BoundingBox DrillMissile::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void DrillMissile::activate()
{
	ErrorLogger::logWarning("DrillMissile activated!");

	isIgnited = true;

	if (isHost())
	{
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Activate, NetworkMessageDestination::Clients);
		msg.send();
	}
}

void DrillMissile::deactivate()
{
	ErrorLogger::logWarning("DrillMissile deactivated!");

	markForDeletion();
	isIgnited = false;

	if (isHost())
	{
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Deactivate, NetworkMessageDestination::Clients);
		msg.send();
	}
}

bool DrillMissile::isActive() const
{
	return isIgnited;
}

