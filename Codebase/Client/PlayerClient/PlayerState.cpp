#include "pch.h"
#include "PlayerState.h"
#include "Client.h"
#include "Scene.h"

DirectX::BoundingBox PlayerState::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void PlayerState::onInternalMessage(int type, DataStream& message)
{
	PlayerStateMessage msgType = static_cast<PlayerStateMessage>(type);
	switch (msgType)
	{
	case PlayerStateMessage::Initialize:
		message >> m_clientId;
		linkToEnemy();
		break;
	default:
		if (m_enemyObject)
			m_enemyObject->onPlayerStateMessage(msgType, message); // forward message
		break;
	}
}

void PlayerState::_draw(const float4x4& matrix)
{
	// Object not visible
}

void PlayerState::_update(double dt)
{
	NetworkObjectIdentifier::collectMessages();
}

void PlayerState::linkToEnemy()
{
	const std::vector<std::shared_ptr<EnemyPlayer>>& enemies = *getScene()->getGameObjects<EnemyPlayer>();
	bool found = false;
	for (size_t i = 0; i < enemies.size(); i++)
	{
		if (enemies[i]->getClientId() == m_clientId) {
			found = true;
			m_enemyObject = enemies[i].get();
			break;
		}
	}
	if (!found) {
		LOG_WARNING("Didnt find EnemyPlayer class. PlayerState object not correctly linked!");
	}

	//const Enemy* enemyClientInfo = nullptr;
	//const std::vector<Enemy>& enemies = Client::getInstance()->m_enemies;
	//for (size_t i = 0; i < enemies.size(); i++)
	//{
	//	if(enemies[i].id)
	//}

	//std::shared_ptr<EnemyPlayer> playerObject = std::make_shared<EnemyPlayer>(m_clientId, );
	//getScene()->addGameObject(playerObject);
	//m_playerObject = playerObject.get();
	//playerObject->initialize(getScene());

	//std::shared_ptr<EnemyPlayer> newEnemy = std::make_shared<EnemyPlayer>(enemyData.id, enemyData.name, enemyData.pos, enemyData.rot, enemyData.dir, enemyData.color, enemyData.health);
	//m_scene.addGameObject(newEnemy);
	//newEnemy->jumpToPos(enemyData.pos);
	//newEnemy->initialize(&m_scene);
}

bool PlayerState::assertHost() const
{
	bool isHost = NetworkObjectIdentifier::isHost();
	if (!isHost) {
		LOG_MESSAGE("Called host function when not host!");
	}
	return !isHost;
}

ClientID PlayerState::getClientId() const
{
	return m_clientId;
}

void PlayerState::initialize(ClientID clientId, GameObject* playerPtr)
{
	if (assertHost())
		return;

	m_clientId = clientId;
	m_playerObject = playerPtr;

	{ // send initialize message
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::Initialize, ClientToServer::NetworkMessageDestination::Clients);
		msg << m_clientId;
		msg.send();
	}
}

void PlayerState::jetpackThruster(bool active)
{
	if (assertHost())
		return;

	ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::JetpackThruster, ClientToServer::NetworkMessageDestination::Clients);
	msg << active;
	msg.send();
}

void PlayerState::jetpackDash(float3 direction)
{
	if (assertHost())
		return;

	ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::JetpackDash, ClientToServer::NetworkMessageDestination::Clients);
	msg << direction;
	msg.send();
}

PlayerState::PlayerState() : GameObject(Identifier::GetClassID<PlayerState>(), PhysicsType::None)
{
}
