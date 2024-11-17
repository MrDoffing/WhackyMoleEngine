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
		//float3 starPos, endPos;
		//float radius;
		//message >> starPos >> endPos >> radius;
		dealDamage();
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
			//m_magnetField.draw(matrix);
			/*float4x4 chargingFieldMatrix = float4x4::CreateScale(m_currentLaserRadius + 0.02f) *
				float4x4::CreateFromQuaternion(m_chargingSphere.getRotation()) *
				float4x4::CreateTranslation(m_chargingSphere.getPosition());
			Graphics::getInstance()->debugDraw_magneticField(m_chargingSphere.getMeshName(), chargingFieldMatrix * matrix, m_chargeFieldColor);*/

			break;
		}
		case MagnetState::Fiering:
		{
			m_magnetField.draw(matrix);
			/*float4x4 laserFieldMatrix = float4x4::CreateScale(m_currentLaserRadius + 0.02f) *
				float4x4::CreateFromQuaternion(m_laser.getRotation()) *
				float4x4::CreateTranslation(m_laser.getPosition());
			Graphics::getInstance()->debugDraw_magneticField(m_laser.getMeshName(), laserFieldMatrix * matrix, m_chargeFieldColor);*/

			break;
		}
		case MagnetState::Deactivating:
		{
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



void MineralMagnet::dealDamage()
{
	Scene* scene = getScene();

	if (isHost())
	{
		// Check minerals
		const std::vector<std::shared_ptr<Mineral>>& minerals = *scene->getGameObjects<Mineral>();
		for (int i = 0; i < minerals.size(); i++)
		{
			if (/*SphereCylinderIntersection(startPos, endPos, radius, minerals[m]->getPosition(), 0.2f)*/ false)
			{
				minerals[i]->takeDamage(50, CLIENT_ID_NULL);
			}
		}
	}
}

void MineralMagnet::shoot(double dt)
{
	if (isHost())
	{
		if (m_fireTimer.update())
		{
			dealDamage();

			ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Damage, NetworkMessageDestination::Clients);
			//msg << pos;
			//msg << intersectionPos;
			//msg << m_currentLaserRadius;
			msg.send();
		}
	}
}



void MineralMagnet::init(ClientID clientIdOwner)
{
	m_owner = clientIdOwner;
}



MineralMagnet::MineralMagnet() : GameObject(Identifier::GetClassID<MineralMagnet>(), PhysicsType::None)
{
	m_magnetField.load("cone.fbx");
	m_magnetField.setScale(float3(m_radius, m_radius, m_range));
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

	float3 downDir = m_rightDir.Cross(m_forwardDir);
	downDir.Normalize();
	float3 dir = downDir * 0.15f + m_forwardDir * 0.2f;

	switch (m_currentState)
	{
	case MineralMagnet::Activating:
		//ErrorLogger::logWarning("Current State: Activating");

		m_currentState = MineralMagnet::Fiering;
		break;

	case MineralMagnet::Fiering:
		//ErrorLogger::log("Current State: Fiering");

		m_magnetField.setPosition(dir);
		m_magnetField.lookTo(m_forwardDir);
		shoot(dt);
		break;

	case MineralMagnet::Deactivating:
		//ErrorLogger::logWarning("Current State: Deactivating");

		m_currentState = MineralMagnet::Inactive;
		break;

	case MineralMagnet::Inactive:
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
