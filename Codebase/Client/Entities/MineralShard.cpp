#include "pch.h"
#include "MineralShard.h"
#include "Graphics.h"
#include "Physics.h"
#include "Scene.h"
#include "AudioController.h"
#include "ImpenetrableBox.h"

MineralShard::MineralShard(float3 pos) : GameObject(Identifier::GetClassID<MineralShard>(), PhysicsType::None)
{
	//attachBox(float3(), float3(), float3(0.05f / 2, 0.05f / 2, 0.05f / 2), float3(0.5f, 0.5f, 0.5f));
	//setMass(5.0f);

	this->setPosition(pos);
	this->setScale(float3(0.1f));
	Taggable::attachTag(Tag::Tag_Pushable);
}

void MineralShard::onDestruction()
{
	if (m_sparkle.get()) {
		m_sparkle->setEmitingState(false);
		m_sparkle->markForDeletion();
	}
}

void MineralShard::_draw(const float4x4& matrix)
{
	if (!m_initialized)
		return; // dont draw if not initialized

	Transformation transform;
	if (m_targetAquired)
	{
		float3 targetPosition = (m_clientPlayerLocked ? getScene()->getPlayer().getPosition() : m_targetEnemyPlayer->getPosition());
		float distance = (getPosition() - targetPosition).Length();
		float linScaleFactor = Clamp<float>(Map(distance, m_grabDistance, m_pullDistance, 1, 0), 0, 1);
		float mappedScaleFactor = 1 - (float)pow(linScaleFactor, 2);
		transform.setScale(mappedScaleFactor);
	}
	else
		transform.setScale(1.f);
	DrawableObject::updateMatrixBuffer(transform.getMatrix() * matrix);
	float3 c = m_mesh.getColor();
	m_objectBuffer.cb_color = float4(c.x, c.y, c.z, 1);
	m_objectBuffer.updateBuffer();

	float dist = float3::DistanceSquared(Graphics::getInstance()->getActiveCamera().getPosition(), getPosition());
	Graphics::getInstance()->pushPipelineInstance(m_pipelineInstance, -dist, RenderingSection::RefractionRendering);
}

void MineralShard::fillPipelineInstances()
{
	m_objectBuffer.init();
	m_objectBuffer.cb_refractionSetting = float4(0.2f, 0.f, 0.f, 0.f);
	m_pipelineInstance = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_Mineral);
	m_pipelineInstance->setConstantBuffer(0, getMatrixBuffer(), PipelineStage::Stage_Vertex);
	m_pipelineInstance->setConstantBuffer(2, m_objectBuffer, PipelineStage::Stage_Fragment);
	m_mesh.getMesh()->fillPipelineInstance(*m_pipelineInstance);
	m_pipelineInstance->setShaderResourceView(4, m_resource->m_texture.getSRV(), PipelineStage::Stage_Fragment);
}

bool MineralShard::raycastWorld(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal)
{
	Scene* scene = getScene();
	if (scene == nullptr)
		return false;

	bool collision = false;

	// terrain
	collision |= scene->m_mc->shortRaycast(rayPosition, rayDirection, distance, intersectionPosition, intersectionNormal);

	// bedrock walls
	const std::vector<std::shared_ptr<ImpenetrableBox>>& boxes = *scene->getGameObjects<ImpenetrableBox>();
	for (size_t i = 0; i < boxes.size(); i++)
		collision |= boxes[i]->raycast(rayPosition, rayDirection, distance, intersectionPosition, intersectionNormal);

	return collision;
}

void MineralShard::updatePhysics(double dt)
{
	if (!m_sleeping)
	{
		m_velocity += float3(0, -1, 0) * m_gravity * (float)dt;

		m_dtAccumulation += dt;
		if ((m_velocity * (float)m_dtAccumulation).Length() > 0.001f)
		{
			// collision
			float3 rayDir = m_velocity * (float)m_dtAccumulation;
			float rayDistance = rayDir.Length();
			rayDir.Normalize();
			float3 rayPos = getPosition();
			int tests = 10;
			float3 intersectionPoint, intersectionNormal;
			while (raycastWorld(rayPos, rayDir, rayDistance, intersectionPoint, intersectionNormal))
			{
				// slide with friction
				float3 gravityDir(0, -1, 0);
				float frictionForce = max(intersectionNormal.Dot(-gravityDir), 0) * m_gravity * m_friction;
				float3 bounce = m_velocity.Dot(intersectionNormal) * intersectionNormal;
				float3 horVel = m_velocity - bounce;
				float3 horDir = horVel;
				horDir.Normalize();
				if (horVel.Length() < frictionForce * dt) {
					horVel *= 0; // friction greater than current force, stop all movement
					m_sleeping = true;
				}
				else
					horVel += -horDir * frictionForce * (float)dt;

				// update velocity
				m_velocity = horVel + intersectionNormal * 0.01f;

				// update ray
				rayDir = m_velocity * (float)m_dtAccumulation;
				rayDistance = rayDir.Length();
				rayDir.Normalize();

				// abort if to many iterations
				if (tests == 0) {
					m_velocity *= 0;
					break;
				}
				else
					tests--;
			}

			//movement
			move(m_velocity * (float)m_dtAccumulation);
			m_velocity -= m_velocity * (1 - (float)pow(m_slowdown, dt));

			m_dtAccumulation = 0; // reset
		}
	}
}

void MineralShard::attemptToClaimForPlayer(ClientID clientId, float3 position)
{
	if (m_claimed)
		return; // already claimed (waiting to be deleted)

	float distanceToPlayer = (position - getPosition()).Length();
	if (distanceToPlayer < m_grabDistance)
	{
		// send message to server
		NetShared::ClaimedMineralShard info;
		info.clientId_claimer = clientId;
		info.nrOfMinerals = 1;
		Client::getInstance()->sendLobbyMessage<NetShared::ClaimedMineralShard>(ClientToServer::LobbyMessage::ClaimedMineralShard, info);

		// Delete shard after pickup
		markForDeletion();

		// mark as claimed
		m_claimed = true;

		bool isOffline = (Client::getInstance()->m_gameState == ClientGameState::offline);
		if (isOffline) { // offline logic
			const std::vector<std::shared_ptr<BotPlayer>>* botPlayers = getScene()->getGameObjects<BotPlayer>();
			bool isLocalPlayer = (clientId == Client::getInstance()->getClientId());
			if (isLocalPlayer) { // is local player
				getScene()->getPlayer().addMinerals(1);
			}
			else if (botPlayers != nullptr) { // is a bot
				for (size_t i = 0; i < botPlayers->size(); i++)
				{
					if (botPlayers->at(i)->getClientId() == clientId) {
						botPlayers->at(i)->giveBagScore(1);
						break;
					}
				}
			}
			// dispatch event
			Event_ClaimedPowerupShard claimEvent;
			claimEvent.clientId_claimer = clientId;
			claimEvent.nrOfMinerals = 1;
			claimEvent.dispatch();
		}
	}
}

void MineralShard::onInternalMessage(int type, DataStream& message)
{
	MessageType state = (MessageType)type;
	switch (state)
	{
	case MessageType::Init: {
		std::string modelName;
		float3 color;
		message >> modelName;
		message >> color;
		init(modelName, color);
		break;
	}
	case MessageType::Transform: { // UDP
		float3 position;
		message >> position;
		m_syncPosition = position;
		break;
	}
	case MessageType::Force: {
		float3 force;
		message >> force;
		addForce(force);
		break;
	}
	}
}

void MineralShard::onExternalMessage(int type, NetworkID networkId_sender, DataStream& message)
{
	if (getScene() == nullptr)
		return;

	ExternalMessageTypes state = (ExternalMessageTypes)type;
	switch (state)
	{
	case ExternalMessageTypes::RequestToClaimShard: {
		std::shared_ptr<GameObject> objSender = getScene()->getGameObject(networkId_sender);
		if (objSender.get()) {
			bool claimResponse = false;
			// claim if not claimed
			if (!m_claimed) {
				m_claimed = true;
				markForDeletion();
				claimResponse = true;
			}
			// send response
			ObjectMessage msg = createExternalMessage(ExternalMessageTypes::RequestToClaimShardResponse, *objSender.get());
			msg << claimResponse;
			msg << (int)1; // claim amount
			msg.send();
		}
		break;
	}
	}
}

DirectX::BoundingBox MineralShard::getLocalBoundingBox() const
{
	return m_mesh.getLocalBoundingBox();
}

void MineralShard::update(double dt)
{
	Scene* scene = getScene();
	if (scene == nullptr)
		return;

	NetworkObjectIdentifier::collectMessages();
	if (NetworkObjectIdentifier::isHost()) {
		if (m_initialized) {
			updatePhysics(dt);

			if (!m_sleeping) { // sync position
				m_syncTimer += (float)dt;
				if (m_syncTimer >= m_syncInterval) {
					m_syncTimer -= m_syncInterval;

					bool reliable = false;
					ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage(MessageType::Transform, ClientToServer::Clients, reliable); // not reliable
					msg << getPosition();
					msg.send();
				}
			}

			// Handle odd case when falling of world
			if (getPosition().y < -1.0f)
			{
				markForDeletion(); // delete if below terrain
				ErrorLogger::logWarning("Mineral fell below ground!");
			}

			// Handle claim logic
			{
				// logic for remote player
				const std::vector<std::shared_ptr<EnemyPlayer>>& enemyPlayers = *getScene()->getGameObjects<EnemyPlayer>();
				for (size_t i = 0; i < enemyPlayers.size(); i++)
				{
					std::shared_ptr<EnemyPlayer> enemyPlayer = enemyPlayers.at(i);
					attemptToClaimForPlayer(enemyPlayer->getClientID(), enemyPlayer->getPosition()); // sends message to server on success.
				}
				// logic for bot
				const std::vector<std::shared_ptr<BotPlayer>>& botPlayers = *getScene()->getGameObjects<BotPlayer>();
				for (size_t i = 0; i < botPlayers.size(); i++)
				{
					std::shared_ptr<BotPlayer> botPlayer = botPlayers.at(i);
					if (!botPlayer->isDead())
						attemptToClaimForPlayer(botPlayer->getClientId(), botPlayer->getPosition()); // sends message to server on success.
				}
				// logic for local player
				const PlayerClient& localPlayer = getScene()->getPlayer();
				attemptToClaimForPlayer(Client::getInstance()->getClientId(), localPlayer.getPosition()); // sends message to server on success.
			}
		}
	}
	else { // is client
		if (m_initialized) { // note: gets initialized after calling NetworkObjectIdentifier::collectMessages()

			// interpolate position
			float3 desiredPosition = m_syncPosition;
			float3 currentPosition = getPosition();
			move((desiredPosition - currentPosition) * (1.f - (float)pow(0.000001f, dt)));

			// Old position syncing
			//float travelSpeed = 30.0f;
			//float3 travelDir = m_targetPos - getPosition();
			//float dist = travelDir.Length();
			//travelDir.Normalize();
			//if (dist < 5)
			//	setPosition(getPosition() + travelDir * dist * travelSpeed * (float)dt);
			//else
			//	setPosition(m_targetPos);

		}
	}
	if (m_initialized) {
		// update sparkle effect
		if (m_sparkle.get()) {
			m_sparkle->setPosition(getPosition());
			m_sparkle->setRotation(getRotation());
			m_sparkle->setScale(getScale());
		}

		// update light params
		m_lightTimer += (float)dt;
		m_light.setIntensity(Map(cos((m_lightTimer + m_lightTimerOffset) * DirectX::XM_2PI * m_lightWavesPerSec), -1, 1, m_lightIntensityRange.x, m_lightIntensityRange.y));
		m_light.setPosition(getPosition() + float3(0, 0.1f, 0));
	}

	m_light.draw();
}

void MineralShard::addForce(float3 force)
{
	m_velocity += force;
	wakeUp();

	if (NetworkObjectIdentifier::isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage(MessageType::Force, ClientToServer::Clients);
		msg << force;
		msg.send();
	}
}

void MineralShard::setVelocity(float3 velocity)
{
	m_velocity = velocity;
	wakeUp();
}

void MineralShard::setModel(std::string modelName)
{
	m_mesh.load(modelName);

	fillPipelineInstances();
}

void MineralShard::setColor(float3 color)
{
	m_mesh.setColor(color);

	m_light.setColor(color);
}

std::string MineralShard::getModelName() const
{
	return m_modelName;
}

float3 MineralShard::getColor() const
{
	return m_mesh.getColor();
}

void MineralShard::init(std::string modelName, float3 color)
{
	m_initialized = true;
	m_modelName = modelName;

	m_sparkle = getScene()->createGameObject<ParticleSystem>();
	m_sparkle->loadPreset("mineralSparkle");
	std::shared_ptr<ParticleCache> cache = m_sparkle->getCache("Cache");
	if (cache.get())
	{
		cache->getDescription().colors[0] = color;
		cache->getDescription().meshShape.load(modelName);
	}

	setModel(modelName);
	setColor(color);

	if (NetworkObjectIdentifier::isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage(MessageType::Init, ClientToServer::Clients);
		msg << modelName;
		msg << color;
		msg.send();
	}
}

void MineralShard::wakeUp()
{
	m_sleeping = false;
}

bool MineralShard::isSleeping()
{
	return m_sleeping;
}

bool MineralShard::isTargetForBug() const
{
	return m_bugTarget;
}

void MineralShard::markAsBugTarget(bool state)
{
	m_bugTarget = state;
}



