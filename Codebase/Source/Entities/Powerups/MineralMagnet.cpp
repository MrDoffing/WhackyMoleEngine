#include "pch.h"
#include "MineralMagnet.h"
#include "ErrorLogger.h"
#include "Scene.h"
#include "Graphics.h"
#include "IOHandler.h"
#include "Mineral.h"
#include "MineralShard.h"
#include "Powerup.h"
#include "Worm.h"
#include "DecorationObject.h"



void MineralMagnet::onInternalMessage(int type, DataStream& message)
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
	case InternalMessage::Stop: {
		stop();
		break;
	}
	case InternalMessage::Damage: {
		float3 starPos, endPos;
		float charge;
		message >> starPos >> endPos >> charge;
		damageMinerals(starPos, endPos, charge * m_damageRadius);
		break;
	}
	case InternalMessage::Transform: {
		float3 position, forwardDir, rightDir;
		message >> position >> forwardDir >> rightDir;
		setPosition(position);
		setOrientation(forwardDir, rightDir);
		break;
	}
	}
}

void MineralMagnet::_draw(const float4x4& matrix)
{
	if (isActive())
	{
		m_magnet.draw(matrix);
		Graphics::getInstance()->debugDraw_magneticField(m_magnetField.getMeshName(), m_magnetField.getMatrix() * matrix, m_magnetFieldColor);
	}
}



int MineralMagnet::getEffectIndex(const std::shared_ptr<PlayerState>& player)
{
	int index = -1;

	//for (int i = 0; i < m_stealEffects.size(); i++)
	//{
	//	//ErrorLogger::logWarning(std::to_string(m_stealEffects[i].player->getClientId()) + " | " + std::to_string(player->getClientId()));
	//	if (m_stealEffects[i].player->getClientId() == player->getClientId())
	//	{
	//		index = i;
	//		break;
	//	}
	//}

	return index;
}

float3 MineralMagnet::getPullDir(const float3& startPos, const float3& endPos, float radius, const float3& shardPos)
{
	//float3 forceDir = (startPos - shardPos);

	float3 v1 = endPos - startPos;
	float3 v2 = startPos - shardPos;
	
	float t = v1.Dot(v2) / v1.Dot(v1);
	float3 closestPoint = startPos - t * (v1);

	//Graphics::getInstance()->debugDraw_line(shardPos, closestPoint, float3(0.0f, 1.0f, 0.0f));

	float3 dirToCenter = closestPoint - shardPos;
	float3 dirToPlayer = startPos - shardPos;
	dirToPlayer.Normalize();
	
	float3 forceDir = dirToCenter + dirToPlayer;
	forceDir.Normalize();

	return forceDir;
}

void MineralMagnet::damageMinerals(const float3& startPos, const float3& endPos, float radius)
{
	Scene* scene = getScene();

	if (isHost())
	{
		// Check minerals
		const std::vector<std::shared_ptr<Mineral>>& minerals = *scene->getGameObjects<Mineral>();
		for (int i = 0; i < minerals.size(); i++)
		{
			if (SphereCylinderIntersection(startPos, endPos, radius, minerals[i]->getPosition(), 0.2f))
			{
				minerals[i]->takeDamage(m_mineraldDamage, CLIENT_ID_NULL);
			}
		}
	}
}

void MineralMagnet::pullInShards(const float3& startPos, const float3& endPos, float radius, float dt)
{
	float3 shardPos, shardVelocity;
	float3 desiredVelocity;
	float3 force;

	const std::vector<std::shared_ptr<MineralShard>>& shards = *getScene()->getGameObjects<MineralShard>();
	for (size_t i = 0; i < shards.size(); i++)
	{
		if (shards[i]->isHost())
		{
			shardPos = shards[i]->getPosition();

			if (SphereCylinderIntersection(startPos, endPos, radius, shardPos, 0.0f)) {
				shards[i]->wakeUp();

				desiredVelocity = getPullDir(startPos, endPos, radius, shardPos) * m_desiredMineralSpeed;
				shardVelocity = shards[i]->getVelocity();
				force = (desiredVelocity - shardVelocity);

				if (force.Length() > m_maxPullForce * dt)
				{
					force.Normalize();
					force *= m_maxPullForce * dt;
				}

				shards[i]->addForce(force);
			}
		}
	}
}

void MineralMagnet::stealMinerals(const float3& startPos, const float3& endPos, float radius, float dt)
{
	const float3 effectPosOffset = float3(0, 0.5f, -0.25f);
	const std::vector<std::shared_ptr<PlayerState>>& players = *getScene()->getGameObjects<PlayerState>();
	PlayerClient& player = getScene()->getPlayer();
	MineralStealEffect stealEffect;
	float3 playerPos;
	int effectIndex = -1;
	bool stealMineral = m_stealMineralTimer.update();

	for (int i = 0; i < players.size(); i++)
	{
		playerPos = players[i]->getPlayerObject()->getPosition();
		
		//std::string playerPosStr = "(" + std::to_string(playerPos.x) + ", " + std::to_string(playerPos.y) + ", " + std::to_string(playerPos.z) + ")";
		//ErrorLogger::logWarning(playerPosStr);

		if (SphereCylinderIntersection(startPos, endPos, radius, playerPos, 0.5f))
		{
			if (stealMineral)
			{

				if (players[i]->getBagScore() > 0 && players[i]->getClientId() != m_owner)
				{

					//effectIndex = getEffectIndex(players[i]);
					//if (effectIndex < 0)
					//{
					//	//ErrorLogger::logWarning("!!!!! Create steal effect for player " + std::to_string(m_owner) + " !!!!!");

					//	stealEffect.player = players[i];
					//	stealEffect.effect = std::make_shared<MineralDepositEffect>();
					//	stealEffect.effect->link(getScene());
					//	stealEffect.effect->init();
					//	stealEffect.effect->setArcHeight(0.0f);
					//	stealEffect.effect->setPosition(playerPos + effectPosOffset);
					//	stealEffect.effect->setTarget(getPosition() + m_magnet.getPosition());
					//	stealEffect.effect->setIfDepositing(true);

					//	m_stealEffects.push_back(stealEffect);
					//}
					/*else if (effectIndex >= 0)
					{
						m_stealEffects[effectIndex].effect->setIfDepositing(true);
					}*/

					players[i]->giveBagScore(-1);
					player.giveBagScore(1);
					m_mineralStolen.play();
				}
				else
				{
					/*effectIndex = getEffectIndex(players[i]);
					if (effectIndex >= 0)
					{
						m_stealEffects[effectIndex].effect->setIfDepositing(false);
					}*/
				}
			}
		}
		else
		{
			/*effectIndex = getEffectIndex(players[i]);
			if (effectIndex >= 0)
			{
				m_stealEffects[effectIndex].effect->setIfDepositing(false);
			}*/
		}
	}

	/*for (unsigned int i = 0; i < m_stealEffects.size(); i++)
	{
		if (m_stealEffects[i].effect->isDepositing())
		{
			playerPos = m_stealEffects[i].player->getPlayerObject()->getPosition();
			m_stealEffects[i].effect->setPosition(playerPos + effectPosOffset);
			m_stealEffects[i].effect->setTarget(getPosition() + m_magnet.getPosition());
			m_stealEffects[i].effect->update(dt);
		}
	}*/

}

float3 MineralMagnet::shoot(float dt)
{
	float3 startPos = getPosition() + m_magnetField.getPosition();
	float3 endPos;
	float3 intersectionNormal;
	float distance = m_range;

	bool laserHit = getScene()->m_mc->raycast_worldSpace(startPos, m_forwardDir, distance, endPos, intersectionNormal);
	if (!laserHit)
	{
		endPos = startPos + m_forwardDir * distance;
	}

	if (isHost())
	{
		if (m_fireTimer.update())
		{
			damageMinerals(startPos, endPos, m_currentCharge * m_damageRadius);

			ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Damage, NetworkMessageDestination::Clients);
			msg << startPos;
			msg << endPos;
			msg << m_currentCharge;
			msg.send();
		}

		stealMinerals(startPos, endPos, m_currentCharge * m_damageRadius, dt);
	}

	pullInShards(startPos, endPos, m_currentCharge * m_pullRadius, dt);

	return endPos;
}



void MineralMagnet::init(ClientID clientIdOwner)
{
	m_owner = clientIdOwner;
}

DirectX::BoundingBox MineralMagnet::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}



MineralMagnet::MineralMagnet() : 
	PowerupItem(PowerupType::Magnet),
	GameObject(Identifier::GetClassID<MineralMagnet>(), PhysicsType::None)
{
	m_magnet.load("Magnet.fbx");
	m_magnet.setScale(0.2f);

	m_magnetField.load("cone.fbx");
	m_magnetField.setScale(float3(m_damageRadius, m_damageRadius, m_range));

	m_magnetSound.setSound("magnetic_field_loop");
	m_magnetSound.setEffects(true);
	m_magnetSound.setVolume(2.0f);

	m_mineralStolen.setSound("mineralPickup1");
}

MineralMagnet::~MineralMagnet()
{
	/*for (unsigned int i = 0; i < m_stealEffects.size(); i++)
	{
		m_stealEffects[i].effect->setIfDepositing(false);
	}*/
}



void MineralMagnet::_update(float dt)
{
	NetworkObjectIdentifier::collectMessages();

	PlayerClient& player = getScene()->getPlayer();

	if (m_owner == player.getClientId())
	{
		setPosition(player.getPosition());
		setOrientation(player.getForward(), player.getRight());
		//setRotation(player.getRotation());
		//setScale(player.getScale());
	}

	if (isHost())
	{
		if (m_syncTimer.update()) {
			bool reliable = false;
			ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Transform, NetworkMessageDestination::Clients, reliable);
			msg << getPosition();
			msg << m_forwardDir;
			msg << m_rightDir;
			msg.send();
		}
	}

	float3 scale;
	float3 downDir = m_rightDir.Cross(m_forwardDir);
	downDir.Normalize();
	float3 dir = downDir * 0.15f + m_forwardDir * 0.3f;
	float3 endPos;
	float coneRadius = 0.0f;

	m_magnetSound.setPosition(getPosition() + dir);

	switch (m_currentState)
	{
	case MineralMagnet::Activating:
		//ErrorLogger::logWarning("Current State: Activating");

		m_currentCharge = Clamp<float>(m_currentCharge + m_chargeSpeed * dt, 0.0f, 1.0f);

		m_magnetSound.setPitch(Lerp<float>(0.4f, 1.0f, m_currentCharge));
		m_magnetField.setPosition(dir);
		m_magnetField.lookTo(m_forwardDir);
		m_magnet.setPosition(dir);
		m_magnet.lookTo(m_forwardDir);

		endPos = shoot(dt);
		endPos -= getPosition() + dir;
		coneRadius = m_currentCharge * m_damageRadius * (endPos.Length() / m_range);

		scale = float3(coneRadius, coneRadius, endPos.Length());
		m_magnetField.setScale(scale);

		if (m_currentCharge >= 1.0f)
		{
			m_currentState = MineralMagnet::Firing;
		}

		break;

	case MineralMagnet::Firing:
		//ErrorLogger::log("Current State: Fiering");

		m_currentCharge = 1.0f;
		m_magnetField.setPosition(dir);
		m_magnetField.lookTo(m_forwardDir);
		m_magnet.setPosition(dir);
		m_magnet.lookTo(m_forwardDir);

		endPos = shoot(dt);
		endPos -= getPosition() + dir;
		coneRadius = m_currentCharge * m_damageRadius * (endPos.Length() / m_range);

		scale = float3(coneRadius, coneRadius, endPos.Length());
		m_magnetField.setScale(scale);

		if (m_powerEffectTimer.update())
		{
			deactivate();
		}

		break;

	case MineralMagnet::Deactivating:
		//ErrorLogger::logWarning("Current State: Deactivating");

		m_currentCharge = Clamp<float>(m_currentCharge - m_chargeSpeed * dt, 0.0f, 1.0f);

		m_magnetSound.setPitch(Lerp<float>(0.4f, 1.0f, m_currentCharge));
		m_magnetField.setPosition(dir);
		m_magnetField.lookTo(m_forwardDir);
		m_magnet.setPosition(dir);
		m_magnet.lookTo(m_forwardDir);

		endPos = shoot(dt);
		endPos -= getPosition() + dir;
		coneRadius = m_currentCharge * m_damageRadius * (endPos.Length() / m_range);

		scale = float3(coneRadius, coneRadius, endPos.Length());
		m_magnetField.setScale(scale);

		if (m_currentCharge <= 0.0f)
		{
			stop();
		}
		break;

	case MineralMagnet::Inactive:

		if (m_magnetSound.isPlaying())
		{
			m_magnetSound.stop();
		}

		/*for (unsigned int i = 0; i < m_stealEffects.size(); i++)
		{
			m_stealEffects[i].effect->setIfDepositing(false);
		}*/

		//ErrorLogger::log("Current State: Inactive");
		break;
	}
}



bool MineralMagnet::isActive() const
{
	return m_currentState != MineralMagnet::Inactive;
}

void MineralMagnet::activate()
{
	PowerupItem::activate();

	m_currentState = MineralMagnet::Activating;
	m_magnetSound.setPitch(m_minPitch);
	m_magnetSound.play(true);
	if (isHost())
	{
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Activate, NetworkMessageDestination::Clients);
		msg.send();
	}
}

void MineralMagnet::deactivate()
{
	if (isActive())
	{
		m_currentState = MineralMagnet::Deactivating;

		if (isHost())
		{
			ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Deactivate, NetworkMessageDestination::Clients);
			msg.send();
		}
	}
}

void MineralMagnet::stop()
{
	PowerupItem::stop();

	m_currentState = MineralMagnet::Inactive;

	if (isHost())
	{
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Stop, NetworkMessageDestination::Clients);
		msg.send();
	}
}

void MineralMagnet::onRemove()
{
	markForDeletion();
}

void MineralMagnet::setOrientation(const float3& forwardDir, const float3& rightDir)
{
	m_forwardDir = forwardDir;
	m_rightDir = rightDir;
}
