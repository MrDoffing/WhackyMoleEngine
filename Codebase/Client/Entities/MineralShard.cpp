#include "pch.h"
#include "MineralShard.h"
#include "Graphics.h"
#include "Physics.h"
#include "Scene.h"
#include "AudioController.h"
#include "ImpenetrableBox.h"

MineralShard::MineralShard(float3 pos) : GameObject(Identifier::GetClassID<MineralShard>(), PhysicsType::Dynamic)
{
	//attachBox(float3(), float3(), float3(0.05f / 2, 0.05f / 2, 0.05f / 2), float3(0.5f, 0.5f, 0.5f));
	//setMass(5.0f);

	this->setPosition(pos);
	this->setScale(float3(0.1f));
	Taggable::attachTag(Tag::Tag_Pushable);
}

MineralShard::~MineralShard()
{

	if (m_sparkle.get()) {
		m_sparkle->setEmitingState(false);
		m_sparkle->markForDeletion();
	}


}

void MineralShard::_draw(const float4x4& matrix)
{
	//if (m_targetAquired)
	//{
	//	float3 targetPosition = (m_clientPlayerLocked ? getScene()->m_player.getPosition() : m_targetEnemyPlayer->getPosition());
	//	float distance = (getPosition() - targetPosition).Length();
	//	float linScaleFactor = Clamp<float>(Map(distance, m_grabDistance, m_pullDistance, 1, 0), 0, 1);
	//	float mappedScaleFactor = 1 - pow(linScaleFactor, 2);
	//	m_mesh.setScale(mappedScaleFactor);
	//}
	//else
	//	m_mesh.setScale(1.f);
	//m_mesh.draw(matrix);
	Transformation transform;
	if (m_targetAquired)
	{
		float3 targetPosition = (m_clientPlayerLocked ? getScene()->m_player.getPosition() : m_targetEnemyPlayer->getPosition());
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


	m_light.setRadius(Map(cos((m_lightTimer + m_lightTimerOffset) * DirectX::XM_2PI * m_lightWavesPerSec), -1, 1, m_lightRadiusRange.x, m_lightRadiusRange.y));
	m_light.setPosition(getPosition() + float3(0, 0.1f, 0));
	m_light.draw();
}

void MineralShard::fillPipelineInstances()
{
	m_objectBuffer.init();
	m_pipelineInstance = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_Mineral);
	m_pipelineInstance->setConstantBuffer(0, getMatrixBuffer(), PipelineStage::Stage_Vertex);
	m_pipelineInstance->setConstantBuffer(2, m_objectBuffer, PipelineStage::Stage_Vertex);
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

DirectX::BoundingBox MineralShard::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

#include "IOHandler.h"
void MineralShard::update(double dt)
{
	if (m_ownerId != Client::getInstance()->m_clientId)
		m_useCollision = false;

	Scene* scene = getScene();
	if (scene == nullptr)
		return;


	if (m_sparkle.get()) {
		m_sparkle->setPosition(getPosition());
		m_sparkle->setRotation(getRotation());
		m_sparkle->setScale(getScale());
	}

	m_lightTimer += (float)dt;

	if (m_ownerId == Client::getInstance()->m_clientId)
	{

		if (!m_sleeping)
		{
			m_velocity += float3(0, -1, 0) * m_gravity * (float)dt;

			m_dtAccumulation += dt;
			if ((m_velocity * (float)m_dtAccumulation).Length() > 0.001f)
			{
				// collision
				if (m_useCollision) {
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
						float frictionForce = max(intersectionPoint.Dot(-gravityDir), 0) * m_gravity * m_friction;
						float3 bounce = m_velocity.Dot(intersectionNormal) * intersectionNormal;
						float3 horVel = m_velocity - bounce;
						m_velocity -= bounce;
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
				}

				//movement
				move(m_velocity * (float)m_dtAccumulation);
				m_velocity -= m_velocity * (1 - (float)pow(m_slowdown, dt));

				m_dtAccumulation = 0; // reset

				//if (m_velocity.Length() < 0.00001f)
				//{
				//	// sleep
				//	m_sleeping = true;
				//}
			}
		}

	}

	float distanceToPlayer = (scene->m_player.getPosition() - getPosition()).Length();
	if (distanceToPlayer < m_grabDistance)
	{
		// player
		AudioController* ac = AudioController::getInstance();
		SoundID pickupSound = ac->createSound("mineral_pickup");
		ac->play(pickupSound); // play pickup sound
		// give player score
		int score = 1;
		// send score event
		DropAmountEvent event;
		event.minerals = score;
		event.dispatch();

		Client::getInstance()->sendTCPData(ClientToServer::packageType::ClaimMineralDrop, m_dropId);
		markForDeletion();
	}

	if (getPosition().y < 0)
	{
		markForDeletion(); // delete if below terrain
		ErrorLogger::logWarning("Mineral fell below ground!");
	}



	/* Fancy Mineral Shard Animation */
	/*
	if (!m_targetAquired)
	{
		std::vector<std::shared_ptr<EnemyPlayer>>* enemies = &scene->m_enemyDummies;
		for (size_t i = 0; i < enemies->size(); i++)
		{
			float distance = (getPosition() - enemies->at(i)->getPosition()).Length();
			if (distance < m_pullDistance) {
				// lock to enemy player
				m_targetEnemyPlayer = enemies->at(i);
				m_clientPlayerLocked = false;
				m_targetAquired = true;
			}
		}
		float distanceToPlayer = (scene->m_player.getPosition() - getPosition()).Length();
		if (distanceToPlayer < m_pullDistance)
		{
			// lock to player
			m_clientPlayerLocked = true;
			m_targetAquired = true;
		}
	}
	else
	{
		if (m_ownerId == Client::getInstance()->m_clientId)
			wakeUp();

		m_slowdown = 0.25f;

		float3 targetPosition = (m_clientPlayerLocked ? scene->m_player.getPosition() : m_targetEnemyPlayer->getPosition());
		float3 toTarget = targetPosition - getPosition();
		float distanceToTarget = toTarget.Length();
		toTarget.Normalize();

		if (distanceToTarget < m_grabDistance)
		{
			if (m_clientPlayerLocked) {
				// player
				AudioController::getInstance()->play("mineral_pickup"); // play pickup sound
				// give player score
				int score = 1;
				// add score
				//scene->m_player.addMinerals(score); //Let the server handle this so only 1 player can get the score form a shard.
				// send score event
				DropAmountEvent event;
				event.minerals = score;
				event.dispatch();

				Client::getInstance()->sendTCPData(ClientToServer::packageType::ClaimMineralDrop, m_dropId);
				markForDeletion();
			}
			else {

			}
		}
		else
		{
			m_useCollision = false; // shutoff collision with terrain
			m_velocity += toTarget * (float)dt * 20.f;

			if (m_ownerId == Client::getInstance()->m_clientId)
				move(m_velocity * (float)dt);
		}
	}

	if (!m_targetAquired && !m_sleeping)
	{
		m_velocity += float3(0, -1, 0) * m_gravity * (float)dt; // apply gravity if not locked to target
	}

	if (!m_sleeping)
	{
		m_dtAccumulation += dt;
		if ((m_velocity * (float)m_dtAccumulation).Length() > 0.001f)
		{
			// collision
			if (m_useCollision) {
				float3 rayDir = m_velocity * (float)m_dtAccumulation;
				float rayDistance = rayDir.Length();
				rayDir.Normalize();
				float3 rayPos = getPosition();
				int tests = 10;
				float3 intersectionPoint, intersectionNormal;
				while (scene->m_mc.shortRaycast(rayPos, rayDir, rayDistance, intersectionPoint, intersectionNormal))
				{
					// slide with friction
					float3 gravityDir(0, -1, 0);
					float frictionForce = max(intersectionPoint.Dot(-gravityDir), 0) * m_gravity * m_friction;
					float3 bounce = m_velocity.Dot(intersectionNormal) * intersectionNormal;
					float3 horVel = m_velocity - bounce;
					m_velocity -= bounce;
					float3 horDir = horVel;
					horDir.Normalize();
					if (horVel.Length() < frictionForce * dt)
						horVel *= 0; // friction greater than current force, stop all movement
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
						ErrorLogger::logWarning("(MineralShard::Update) Many Intersection tests");
						m_velocity *= 0;
						break;
					}
					else
						tests--;
				}
			}

			//movement
			if (m_ownerId == Client::getInstance()->m_clientId)
				move(m_velocity * (float)m_dtAccumulation);
			m_velocity -= m_velocity * (1 - (float)pow(m_slowdown, dt));

			m_dtAccumulation = 0; // reset
		}
		else {
			// sleep
			m_sleeping = true;
		}
	}
	*/


}

void MineralShard::addForce(float3 force)
{
	m_velocity += force;
	wakeUp();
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

	m_light.setDiffuseColor(color);
	m_light.setSpecularColor(color);
}

void MineralShard::setDropId(int id)
{
	m_dropId = id;
}

void MineralShard::setOwnerId(int id)
{
	m_ownerId = id;
}

int MineralShard::getDropId() const
{
	return m_dropId;
}

int MineralShard::getOwnerId() const
{
	return m_ownerId;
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
	m_modelName = modelName;


	m_sparkle = getScene()->createGameObject<ParticleSystem>();
	m_sparkle->loadPreset("mineralSparkle");
	std::shared_ptr<ParticleCache> cache = m_sparkle->getCache("Cache");
	if (cache.get()) {
		cache->getDescription().colors[0] = color;
		cache->getDescription().meshShape.load(modelName);
	}



	setModel(modelName);
	setColor(color);
}

void MineralShard::wakeUp()
{
	m_sleeping = false;
}



