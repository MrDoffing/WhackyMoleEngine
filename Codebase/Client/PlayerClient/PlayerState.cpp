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
	case PlayerStateMessage::Initialize: {
		PlayerData data;
		message >> data;
		m_data = data;
		setupEnemy(data);
		break;
	}
	case PlayerStateMessage::UpdateEnemy: {
		UpdateEnemyData data;
		message >> data;
		// Sync enemy from data
		if (m_enemyObject) {
			m_enemyObject->lerpToPos(data.position);
			m_enemyObject->setTargetRotation(data.rotation);
			m_enemyObject->startGrapple(data.grappleData.startGrapple, data.grappleData.grapplePos, data.grappleData.grappleDir);
			m_enemyObject->stopGrapple(data.grappleData.stopGrapple);
			m_enemyObject->setAnimation(data.animation);
			m_enemyObject->setDig(data.animation.type == NetShared::AnimationEvent::Dig);
		}
		break;
	}
	case PlayerStateMessage::GiveBagScore: {
		int score;
		message >> score;
		giveBagScore(score);
		break;
	}
	case PlayerStateMessage::Update_BagScore:
		message >> m_data.scoreBag;
		break;
	case PlayerStateMessage::Update_BankScore:
		message >> m_data.scoreBank;
		break;
	case PlayerStateMessage::Update_Health:
		message >> m_data.health;
		break;
	case PlayerStateMessage::Request_giveBagScore: {
		int score;
		message >> score;
		giveBagScore(score);
		break;
	}
	case PlayerStateMessage::Request_giveBankScore: {
		int score;
		message >> score;
		giveBankScore(score);
		break;
	}
	case PlayerStateMessage::Request_DealDamage: {
		float damage;
		ClientID sourceID;
		int damageType;
		float3 knockback;
		message >> damage >> sourceID >> damageType >> knockback;
		dealDamage(damage, sourceID, (NetShared::DamageType)damageType, knockback);
		break;
	}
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

void PlayerState::setupEnemy(const PlayerData& data)
{
	if (!SceneItem::isLinked())
		return;
	Scene& scene = *getScene();

	float3 pos = float3::Zero;
	DirectX::SimpleMath::Quaternion rot = DirectX::SimpleMath::Quaternion::Identity;
	float3 dir = float3(0, 0, 1);
	std::shared_ptr<EnemyPlayer> enemy = std::make_shared<EnemyPlayer>(this, data.name, pos, rot, dir, data.teamColor, data.health);
	scene.addGameObject(enemy);
	enemy->jumpToPos(pos);
	enemy->initialize(&scene);
	m_enemyObject = enemy;
}

bool PlayerState::assertHost() const
{
	bool isHost = NetworkObjectIdentifier::isHost();
	if (!isHost) {
		LOG_MESSAGE("Called host function when not host!");
	}
	return !isHost;
}

GameObject* PlayerState::getGameObject() const
{
	if (m_playerObject)
		return m_playerObject;
	else if (m_enemyObject.get())
		return m_enemyObject.get();
	else
		return nullptr;
}

ClientID PlayerState::getClientId() const
{
	return m_data.clientId;
}

float PlayerState::getMaxHealth() const
{
	return m_data.maxHealth;
}

float PlayerState::getHealth() const
{
	return m_data.health;
}

int PlayerState::getBagScore() const
{
	return m_data.scoreBag;
}

void PlayerState::giveBagScore(int score)
{
	if (NetworkObjectIdentifier::isHost()) {
		m_data.scoreBag += score;
		// Sync
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::Update_BagScore, ClientToServer::NetworkMessageDestination::Clients);
		msg << m_data.scoreBag;
		msg.send();
	}
	else {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::Request_giveBagScore, ClientToServer::NetworkMessageDestination::Clients);
		msg << score;
		msg.send();
	}
}

int PlayerState::getBankScore() const
{
	return m_data.scoreBank;
}

void PlayerState::giveBankScore(int score)
{
	if (NetworkObjectIdentifier::isHost()) {
		int actualScore = min(score, m_data.scoreBag); // clamp to bag amount
		// transfer score
		m_data.scoreBag -= actualScore;
		m_data.scoreBank += actualScore;
		{ // Sync bag
			ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::Update_BagScore, ClientToServer::NetworkMessageDestination::Clients);
			msg << m_data.scoreBag;
			msg.send();
		}
		{ // Sync bank
			ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::Update_BankScore, ClientToServer::NetworkMessageDestination::Clients);
			msg << m_data.scoreBank;
			msg.send();
		}
	}
	else {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::Request_giveBankScore, ClientToServer::NetworkMessageDestination::Host);
		msg << score;
		msg.send();
	}
}

bool PlayerState::isAlive() const
{
	return m_data.health > 0;
}

void PlayerState::dealDamage(float damage, ClientID sourceID, NetShared::DamageType damageType, float3 knockback)
{
	if (NetworkObjectIdentifier::isHost()) {
		m_data.health = Clamp<float>(m_data.health - damage, 0, m_data.maxHealth);
		// Sync
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::Update_Health, ClientToServer::NetworkMessageDestination::Clients);
		msg << m_data.health;
		msg.send();
	}
	else {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::Request_DealDamage, ClientToServer::NetworkMessageDestination::Host);
		msg << damage << sourceID << (int)damageType << knockback;
		msg.send();
	}
}

void PlayerState::initialize(const PlayerData& data, GameObject* playerPtr)
{
	if (assertHost())
		return;

	m_data = data;
	m_playerObject = playerPtr;

	{ // send initialize message
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::Initialize, ClientToServer::NetworkMessageDestination::Clients);
		msg << data;
		msg.send();
	}
}

void PlayerState::updateEnemy(const UpdateEnemyData& data)
{
	if (assertHost())
		return;

	ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::UpdateEnemy, ClientToServer::NetworkMessageDestination::Clients);
	msg << data;
	msg.send();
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
	ECS_Entity::addComponent(static_cast<I_Player*>(this));
}
