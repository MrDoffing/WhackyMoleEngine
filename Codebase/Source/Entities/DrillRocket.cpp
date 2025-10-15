#include "pch.h"
#include "DrillRocket.h"
#include "ErrorLogger.h"
#include "Scene.h"
#include "Graphics.h"
#include "IOHandler.h"
#include "MineralShard.h"
#include "Powerup.h"
#include "Worm.h"
#include "DecorationObject.h"
#include "BotPlayer.h"
#include "Mineral.h"
#include "ImpenetrableBox.h"

void DrillRocket::onInternalMessage(int type, DataStream& message)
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
		message >> m_syncPosition >> m_syncRotation >> m_syncScale;
		m_syncMessageReceived = true;
		break;
	}
	}
}

void DrillRocket::_draw(const float4x4& matrix)
{
	//float4x4 rotMatrix = float4x4::CreateRotationX(DirectX::XM_PI);
	//m_drillHead.draw(rotMatrix * matrix);
	//m_drillBody.draw(rotMatrix * matrix);
	m_drillHead.draw(matrix);
	m_drillBody.draw(matrix);
}

bool DrillRocket::withinDamageRadius(const float3& position, float radius)
{
	bool intersects = false;

	float3 distanceVec = getPosition() - position;
	if (distanceVec.Length() <= ((m_damageRadius * getScale().x) + radius))
	{
		intersects = true;
	}

	return intersects;
}

void DrillRocket::dealDamage()
{
	Scene* scene = getScene();

	// Terrain damage
	if (scene->m_mc->getAvgNormTerrainValueInArea(getPosition(), m_terrainDamageRadius * getScale().x) >= m_rockHitSoundThreshold)
	{
		m_rockHit.setPosition(getPosition());
		m_rockHit.play();
	}
	scene->m_mc->damageSphere(getPosition(), m_terrainDamageRadius * getScale().x);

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
			worms[i]->damageSphere(getPosition(), m_damageRadius * getScale().x, m_damage, m_owner);
		}

		// bedrock
		bool collision = false;
		const std::vector<std::shared_ptr<ImpenetrableBox>>& boxes = *scene->getGameObjects<ImpenetrableBox>();
		float distance = m_terrainDamageRadius;
		float3 intersectionPoint, intersectionNormal;
		for (size_t i = 0; i < boxes.size(); i++)
			collision |= boxes[i]->raycast(getPosition(), getForward(), distance, intersectionPoint, intersectionNormal);

		if (collision)
			deactivate();
	}

}

void DrillRocket::updateMovement(float dt)
{
	if (isHost())
	{
		float3 curPosition = getPosition();
		curPosition += getForward() * m_currentSpeed * dt;
		setPosition(curPosition);
	}
}

void DrillRocket::updateChargeUp(float dt)
{
	if (isHost())
	{
		if (m_currentChargeUpTime < m_chargUpTime)
		{
			m_currentChargeUpTime += dt;
		}
		Clamp<float>(m_currentChargeUpTime, 0.0f, m_chargUpTime);

		float chargeUp = m_currentChargeUpTime / m_chargUpTime;
		//float scale = Lerp<float>(m_startScale, 1.0f, chargeUp);
		m_currentSpeed = Lerp<float>(0.0f, m_maxSpeed, chargeUp);
		//setScale(float3(scale, scale, scale));

		//ErrorLogger::logWarning("----------- Charge: " + std::to_string(chargeUp));
		//ErrorLogger::logWarning("----------- Scale: " + std::to_string(scale));
	}
}



void DrillRocket::init(ClientID clientIdOwner)
{
	m_owner = clientIdOwner;
	//setScale(float3(m_startScale, m_startScale, m_startScale));

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Init, NetworkMessageDestination::Clients);
		msg << clientIdOwner;
		msg.send();
	}

	if (m_trailParticles.get() == nullptr)
	{
		m_trailParticles = SceneItem::getScene()->createGameObject<ParticleSystem>();
		m_trailParticles->loadPreset(m_particleTrailName);
		m_trailParticles->setScale(float3(3.0f, 3.0f, 3.0f));
	}
}



DrillRocket::DrillRocket() : GameObject(Identifier::GetClassID<DrillRocket>(), PhysicsType::None)
{
	// Models
	m_drillHead.load("drillRocket_head.fbx");
	m_drillBody.load("drillRocket_body.fbx");

	// Sounds
	m_rockHit.setSound("hitRock");
	m_drillSound.setSound("big_drill");
	m_drillSound.setSoundAttenuation(exponentialAttenuation, 0.7f, 1.0f);
}

DrillRocket::~DrillRocket()
{
	m_drillSound.stop();

	if (m_trailParticles.get()) {
		m_trailParticles->setEmitingState(false);
		m_trailParticles->markForDeletion();
	}
}



void DrillRocket::update(float dt)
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
			msg << getScale();
			msg.send();
		}

		if (m_damageTimer.update())
		{
			dealDamage();

			ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Damage, NetworkMessageDestination::Clients);
			msg.send();
		}
	}
	else
	{
		if (m_syncMessageReceived) 
		{
			// interpolate position
			float3 desiredPosition = m_syncPosition;
			float3 currentPosition = getPosition();
			move((desiredPosition - currentPosition) * (1.f - (float)pow(0.000001f, dt)));

			// interpolate rotation
			setRotation(DirectX::SimpleMath::Quaternion::Lerp(getRotation(), m_syncRotation, 1.f - (float)pow(0.000001f, dt)));

			// interpolate scale
			setScale(Lerp<float3>(getScale(), m_syncScale, 1.f - (float)pow(0.000001f, dt)));
		}
	}

	if (isIgnited)
	{
		updateMovement(dt);
		updateChargeUp(dt);

	}

	if (m_trailParticles.get()) {
		m_trailParticles->setPosition(getPosition());
		m_trailParticles->lookTo(-1.0f * getForward());
	}

	m_drillSound.setPosition(getPosition());
}

DirectX::BoundingBox DrillRocket::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void DrillRocket::activate()
{
	isIgnited = true;
	m_drillSound.setPosition(getPosition());
	m_drillSound.play(true);
	m_drillSound.fadeIn(0.5f);

	if (isHost())
	{
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Activate, NetworkMessageDestination::Clients);
		msg.send();
	}
}

void DrillRocket::deactivate()
{
	if (m_trailParticles.get()) {
		m_trailParticles->setEmitingState(false);
		m_trailParticles->markForDeletion();
	}
	m_drillSound.stop();

	markForDeletion();
	isIgnited = false;

	if (isHost())
	{
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Deactivate, NetworkMessageDestination::Clients);
		msg.send();
	}
}

bool DrillRocket::isActive() const
{
	return isIgnited;
}

