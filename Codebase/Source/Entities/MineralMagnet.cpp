#include "pch.h"
#include "MineralMagnet.h"
#include "ErrorLogger.h"
#include "Scene.h"
#include "Graphics.h"
#include "IOHandler.h"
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
		dealDamage(starPos, endPos, charge * m_damageRadius);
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
	switch (m_currentState)
	{
		case MagnetState::Activating:
		{
			m_magnet.draw(matrix);
			Graphics::getInstance()->debugDraw_magneticField(m_magnetField.getMeshName(), m_magnetField.getMatrix() * matrix, m_magnetFieldColor);

			//m_magnetField.draw(matrix);
			/*float4x4 chargingFieldMatrix = float4x4::CreateScale(m_currentLaserRadius + 0.02f) *
				float4x4::CreateFromQuaternion(m_chargingSphere.getRotation()) *
				float4x4::CreateTranslation(m_chargingSphere.getPosition());
			Graphics::getInstance()->debugDraw_magneticField(m_chargingSphere.getMeshName(), chargingFieldMatrix * matrix, m_chargeFieldColor);*/

			break;
		}
		case MagnetState::Fiering:
		{
			m_magnet.draw(matrix);
			Graphics::getInstance()->debugDraw_magneticField(m_magnetField.getMeshName(), m_magnetField.getMatrix() * matrix, m_magnetFieldColor);

			break;
		}
		case MagnetState::Deactivating:
		{
			m_magnet.draw(matrix);
			Graphics::getInstance()->debugDraw_magneticField(m_magnetField.getMeshName(), m_magnetField.getMatrix() * matrix, m_magnetFieldColor);

			//m_magnetField.draw(matrix);
			/*float4x4 laserFieldMatrix = float4x4::CreateScale(m_currentLaserRadius + 0.02f) *
				float4x4::CreateFromQuaternion(m_laser.getRotation()) *
				float4x4::CreateTranslation(m_laser.getPosition());
			Graphics::getInstance()->debugDraw_magneticField(m_laser.getMeshName(), laserFieldMatrix * matrix, m_chargeFieldColor);*/

			break;
		}
		case MagnetState::Inactive:
		{
			break;
		}
	}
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

void MineralMagnet::dealDamage(const float3& startPos, const float3& endPos, float radius)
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

void MineralMagnet::pullInShards(const float3& startPos, const float3& endPos, float radius, double dt)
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
				force = desiredVelocity - shardVelocity;

				if (force.Length() > m_maxPullForce)
				{
					force.Normalize();
					force *= m_maxPullForce;
				}

				shards[i]->addForce(force * m_fireRate);
			}
		}
	}
}

void MineralMagnet::shoot(double dt)
{
	float3 startPos = getPosition() + m_magnetField.getPosition();
	float3 endPos = startPos + m_forwardDir * m_range;

	if (isHost())
	{
		if (m_fireTimer.update())
		{
			dealDamage(startPos, endPos, m_currentCharge * m_damageRadius);

			ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Damage, NetworkMessageDestination::Clients);
			msg << startPos;
			msg << endPos;
			msg << m_currentCharge;
			msg.send();
		}

		pullInShards(startPos, endPos, m_currentCharge * m_pullRadius, dt);
	}
}



void MineralMagnet::init(ClientID clientIdOwner)
{
	m_owner = clientIdOwner;
}



MineralMagnet::MineralMagnet() : GameObject(Identifier::GetClassID<MineralMagnet>(), PhysicsType::None)
{
	m_magnet.load("Magnet.fbx");
	m_magnet.setScale(0.2f);

	m_magnetField.load("cone.fbx");
	m_magnetField.setScale(float3(m_damageRadius, m_damageRadius, m_range));

	m_magnetSound.setSound("magnetic_field_loop");
	m_magnetSound.setEffects(true);
	m_magnetSound.setVolume(2.0f);
}

MineralMagnet::~MineralMagnet()
{
}



void MineralMagnet::update(double dt)
{
	NetworkObjectIdentifier::collectMessages();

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
	//float3 dir = downDir * 0.15f + m_forwardDir * 0.2f;
	float3 dir = downDir * 0.15f + m_forwardDir * 0.3f;

	m_magnetSound.setPosition(getPosition() + dir);

	switch (m_currentState)
	{
	case MineralMagnet::Activating:
		//ErrorLogger::logWarning("Current State: Activating");

		m_currentCharge = Clamp<float>(m_currentCharge + m_chargeSpeed * dt, 0.0f, 1.0f);

		m_magnetSound.setPitch(Lerp<float>(0.4, 1.0f, m_currentCharge));
		scale = float3(m_currentCharge * m_damageRadius, m_currentCharge * m_damageRadius, m_range);
		m_magnetField.setScale(scale);
		m_magnetField.setPosition(dir);
		m_magnetField.lookTo(m_forwardDir);
		m_magnet.setPosition(dir);
		m_magnet.lookTo(m_forwardDir);
		shoot(dt);

		if (m_currentCharge >= 1.0f)
		{
			m_currentState = MineralMagnet::Fiering;
		}

		break;

	case MineralMagnet::Fiering:
		//ErrorLogger::log("Current State: Fiering");

		m_currentCharge = 1.0f;
		scale = float3(m_currentCharge * m_damageRadius, m_currentCharge * m_damageRadius, m_range);
		m_magnetField.setScale(scale);
		m_magnetField.setPosition(dir);
		m_magnetField.lookTo(m_forwardDir);
		m_magnet.setPosition(dir);
		m_magnet.lookTo(m_forwardDir);
		shoot(dt);
		break;

	case MineralMagnet::Deactivating:
		//ErrorLogger::logWarning("Current State: Deactivating");

		m_currentCharge = Clamp<float>(m_currentCharge - m_chargeSpeed * dt, 0.0f, 1.0f);

		m_magnetSound.setPitch(Lerp<float>(0.4, 1.0f, m_currentCharge));
		scale = float3(m_currentCharge * m_damageRadius, m_currentCharge * m_damageRadius, m_range);
		m_magnetField.setScale(scale);
		m_magnetField.setPosition(dir);
		m_magnetField.lookTo(m_forwardDir);
		m_magnet.setPosition(dir);
		m_magnet.lookTo(m_forwardDir);
		shoot(dt);

		if (m_currentCharge <= 0.0f)
		{
			m_currentState = MineralMagnet::Inactive;
		}
		break;

	case MineralMagnet::Inactive:
		if (m_magnetSound.isPlaying())
		{
			m_magnetSound.stop();
		}
		//ErrorLogger::log("Current State: Inactive");
		break;
	}
}

DirectX::BoundingBox MineralMagnet::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}



bool MineralMagnet::isActive() const
{
	return m_currentState != MineralMagnet::Inactive;
}

void MineralMagnet::activate()
{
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
	m_currentState = MineralMagnet::Inactive;

	if (isHost())
	{
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Stop, NetworkMessageDestination::Clients);
		msg.send();
	}
}

void MineralMagnet::setOrientation(const float3& forwardDir, const float3& rightDir)
{
	m_forwardDir = forwardDir;
	m_rightDir = rightDir;
}
