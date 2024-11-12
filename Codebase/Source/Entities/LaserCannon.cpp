#include "pch.h"
#include "LaserCannon.h"
#include "ErrorLogger.h"
#include "Scene.h"
#include "Graphics.h"
#include "IOHandler.h"
#include "MineralShard.h"
#include "Powerup.h"
#include "Worm.h"
#include "DecorationObject.h"



void LaserCannon::onInternalMessage(int type, DataStream& message)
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
			float radius;
			message >> starPos >> endPos >> radius;
			dealDamage(starPos, endPos, radius);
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

bool LaserCannon::rayHit(const float3& rayStart, const float3& rayEnd, float laserRadius, const float3& objCenter, float objRadius)
{
	bool hit = false;

	if ((min(rayStart.x, rayEnd.x) <= (objCenter.x - objRadius) && (objCenter.x + objRadius) <= max(rayStart.x, rayEnd.x)) &&
		(min(rayStart.y, rayEnd.y) <= (objCenter.y - objRadius) && (objCenter.y + objRadius) <= max(rayStart.y, rayEnd.y)) &&
		(min(rayStart.z, rayEnd.z) <= (objCenter.z - objRadius) && (objCenter.z + objRadius) <= max(rayStart.z, rayEnd.z)))
	{

		float3 rayDir = rayEnd - rayStart;
		rayDir.Normalize();

		float3 result;
		float3 PM = objCenter - rayStart;
		float3 rayProjection = (PM.Dot(rayDir) / rayDir.Length()) * rayDir;
		PM.Cross(rayProjection, result);

		if (result.Length() / rayProjection.Length() <= laserRadius + objRadius)
		{
			hit = true;
		}
	}

	return hit;
}



float3 LaserCannon::nearestPoint(const float3& startPos, const float3& endPos, const float3& center, float radius)
{
	//bool hit = false;

	float3 line_direction = endPos - startPos;
	float line_length = line_direction.Length();
	line_direction.Normalize();
	float project_length = Clamp<float>(line_direction.Dot(center - startPos), 0.0f, line_length);
	float3 nearestPoint = startPos + line_direction * project_length;

	return nearestPoint;
}

std::vector<float3> LaserCannon::generatePointsOnSphere(int numPoints) 
{
	std::vector<float3> points;
	points.reserve(numPoints);

	// The golden angle in radians
	const float goldenAngle = (float)M_PI * (3.0f - std::sqrtf(5.0f));

	for (int i = 0; i < numPoints; ++i) {
		float theta = goldenAngle * i;                    // Calculate the angle for the current point
		float z = 1.0f - (2.0f * i) / (numPoints - 1.0f); // Map i to the interval [-1, 1] for the z-coordinate
		float radius = std::sqrt(1.0f - z * z);           // Calculate the radius of the circle at this z

		float x = radius * std::cos(theta);               // Convert polar coordinates to Cartesian (x, y, z)
		float y = radius * std::sin(theta);

		points.push_back(float3{ x, y, z });              // Store the point
	}

	return points;
}



void LaserCannon::dealDamage(float3 startPos, float3 endPos, float radius)
{
	float laserDistance = DirectX::SimpleMath::Vector3::Distance(startPos, endPos);
	float objectDistance = 60.0f;
	float3 intersectionPos, intersectionNormal;
	Scene* scene = getScene();

	// Terrain damage
	scene->m_mc->damageSphere(endPos, radius * m_terrainDamageMultiplier);

	// wake up mineral shards
	const std::vector<std::shared_ptr<MineralShard>>& shards = *scene->getGameObjects<MineralShard>();
	for (size_t i = 0; i < shards.size(); i++)
	{
		if (rayHit(startPos, endPos, radius, shards[i]->getPosition(), 0.0f)) {
			shards[i]->wakeUp();
		}
	}

	// Check for player
	PlayerClient& player = scene->getPlayer();
	if (player.getId() != m_owner && rayHit(startPos, endPos, radius, player.getCenterPosition(), 0.5f))
	{
		//ErrorLogger::logWarning("Hitting player with laser!! " + std::to_string(player.getID()) + " " + std::to_string(m_owner));

		scene->getPlayer().dealDamage(m_damage, m_owner, NetShared::DamageType::Pickaxe, float3(0.0f, 0.0f, 0.0f));
		Graphics::getInstance()->getCamera(0).shake(0.1f, 0.3f);
	}

	{ // Check for decor
		const std::vector<std::shared_ptr<DecorationObject>>& decor = *scene->getGameObjects<DecorationObject>();
		for (int m = 0; m < decor.size(); m++)
		{
			if (rayHit(startPos, endPos, radius, decor[m]->getPosition(), 0.2f))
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
			if (rayHit(startPos, endPos, radius, bot->getPosition(), 0.5f))
			{
				bot->dealDamage(m_damage, m_owner, NetShared::DamageType::Pickaxe, float3(0.0f, 0.0f, 0.0f));
			}
		}
	}

	if (isHost())
	{
		// Check minerals
		const std::vector<std::shared_ptr<Mineral>>& minerals = *scene->getGameObjects<Mineral>();
		for (int m = 0; m < minerals.size(); m++)
		{
			if (rayHit(startPos, endPos, radius, minerals[m]->getPosition(), 0.2f))
			{
				int nrMinerals = minerals[m]->getRemainingShards();
				minerals[m]->spawnShards(min(nrMinerals, 5));
				minerals[m]->takeDamage(50);
			}
		}

		// Check Powerup boxes
		const std::vector<std::shared_ptr<PowerupBox>>& powerupBoxes = *scene->getGameObjects<PowerupBox>();
		for (int m = 0; m < powerupBoxes.size(); m++)
		{
			if (rayHit(startPos, endPos, radius, powerupBoxes[m]->getPosition(), 0.3f))
			{
				NetworkPowerupBox box;
				box.networkId = powerupBoxes[m]->getNetworkId();
				box.dmg = 50; // hardcoded damage
				box.position = powerupBoxes[m]->getCenterPosition();
				box.type = powerupBoxes[m]->getPowerupType();

				Client::getInstance()->sendLobbyMessage(ClientToServer::LobbyMessage::DamagePowerupBox, box);
			}
		}

		// Check worms
		const std::vector<std::shared_ptr<Worm>>& worms = *scene->getGameObjects<Worm>();
		for (size_t i = 0; i < worms.size(); i++)
		{
			worms[i]->damageCylinder(startPos, endPos, radius, m_damage, m_owner);
		}
	}

}

void LaserCannon::shoot(double dt)
{
	float3 pos = getPosition() + m_laser.getPosition();

	float3 intersectionPos, intersectionNormal;
	float distance = 60;

	bool laserHit = getScene()->m_mc->raycast_worldSpace(pos, m_forwardDir, distance, intersectionPos, intersectionNormal);
	if (!laserHit)
	{
		intersectionPos = pos + m_forwardDir * 60;
	}

	if (isHost())
	{
		m_currentTime += (float)dt;
		if (m_currentTime >= m_fireRate)
		{
			m_currentTime -= m_fireRate;
			dealDamage(pos, intersectionPos, m_currentLaserRadius);

			ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Damage, ClientToServer::Clients);
			msg << pos;
			msg << intersectionPos;
			msg << m_currentLaserRadius;
			msg.send();
		}
	}

	m_laser.lookAt(intersectionPos - getPosition());

	float3 laserDir = intersectionPos - pos;
	m_laser.setScale(float3(m_currentLaserRadius, m_currentLaserRadius, laserDir.Length()));

	m_laserParticles->setEmitingState(true);
	m_laserParticles->setPosition(intersectionPos);
	m_laserParticles->lookAt(-laserDir + intersectionPos);
}

void LaserCannon::_draw(const float4x4& matrix)
{
	//float4x4 chargingFieldMatrix = m_chargingSphere.getMatrix();
	//float4x4 laserFieldMatrix = m_laser.getMatrix();

	switch (m_currentState)
	{
		case LaserState::Charging:
		{
			m_chargingSphere.draw(matrix);
			/*float4x4 chargingFieldMatrix = float4x4::CreateScale(m_currentLaserRadius + 0.02f) * 
				float4x4::CreateFromQuaternion(m_chargingSphere.getRotation()) *
				float4x4::CreateTranslation(m_chargingSphere.getPosition());
			Graphics::getInstance()->debugDraw_magneticField(m_chargingSphere.getMeshName(), chargingFieldMatrix * matrix, m_chargeFieldColor);*/
	
			DebugDrawLineBatch batch;

			// draw ingoing lines
			constexpr int nrLines = 150;
			constexpr float lineLength = 0.05f;
			std::vector<float3> pointsOnSphere = generatePointsOnSphere(nrLines);
			const float4x4 nonRotMatrix = m_chargingSphere.getTranslateMatrix() * getTranslateMatrix();
			for (int i = 0; i < nrLines; i++)
			{
				const float3 point = float3::Transform(pointsOnSphere[i] * m_laserRadius, nonRotMatrix);
				const float time = m_currentActivationTime + i * 2.0f / (float)nrLines;
				const float interpolateValue = fmodf(time, 1.0f);
				const float3 pointOut = Lerp(point, m_chargingSphere.getPosition() + getPosition(), interpolateValue);
				const float3 pointIn = Lerp(point, m_chargingSphere.getPosition() + getPosition(), max(interpolateValue - lineLength, 0.0f));
				batch.add(pointOut, pointIn, m_chargeFieldColor);
			}

			batch.draw();

			break;
		}
		case LaserState::Fiering:
		{
			m_laser.draw(matrix);
			/*float4x4 laserFieldMatrix = float4x4::CreateScale(m_currentLaserRadius + 0.02f) * 
				float4x4::CreateFromQuaternion(m_laser.getRotation()) *
				float4x4::CreateTranslation(m_laser.getPosition());
			Graphics::getInstance()->debugDraw_magneticField(m_laser.getMeshName(), laserFieldMatrix * matrix, m_chargeFieldColor);*/

			break;
		}
		case LaserState::Deactivating:
		{
			m_laser.draw(matrix);
			/*float4x4 laserFieldMatrix = float4x4::CreateScale(m_currentLaserRadius + 0.02f) *
				float4x4::CreateFromQuaternion(m_laser.getRotation()) *
				float4x4::CreateTranslation(m_laser.getPosition());
			Graphics::getInstance()->debugDraw_magneticField(m_laser.getMeshName(), laserFieldMatrix * matrix, m_chargeFieldColor);*/

			break;
		}
		case LaserState::Inactive:
		{
			break;
		}
	}

}

void LaserCannon::init(ClientID clientIdOwner)
{
	m_owner = clientIdOwner;

	m_laserParticles = getScene()->createGameObject<ParticleSystem>();
	m_laserParticles->loadPreset("laserHit");

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Init, ClientToServer::Clients);
		msg << clientIdOwner;
		msg.send();
	}
}

LaserCannon::LaserCannon() : GameObject(Identifier::GetClassID<LaserCannon>(), PhysicsType::None)
{
	m_chargingSphere.load("laserSphere.fbx");
	m_chargingSphere.setScale(m_currentLaserRadius);

	m_laser.load("Laser.fbx");
	m_laser.setScale(float3(m_laserRadius, m_laserRadius, 1.0f));
}

LaserCannon::~LaserCannon()
{
	if (m_laserParticles.get()) {
		m_laserParticles->setEmitingState(false);
		m_laserParticles->markForDeletion();
	}
}

void LaserCannon::update(double dt)
{
	NetworkObjectIdentifier::collectMessages();

	if (isHost())
	{
		m_syncTimer += (float)dt;
		if (m_syncTimer >= m_syncInterval) {
			m_syncTimer -= m_syncInterval;

			bool reliable = false;
			ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Transform, ClientToServer::Clients, reliable); // not reliable
			msg << getPosition();
			msg << m_forwardDir;
			msg << m_rightDir;
			msg.send();
		}
	}

	float3 downDir = m_rightDir.Cross(m_forwardDir);
	downDir.Normalize();

	float3 dir = downDir * 0.15f + m_forwardDir * 0.2f;
	//float3 lookDir = /*getPosition() +*/ dir * 2.0f; //* 2.0f;//0.5f;
	switch (m_currentState)
	{

	case LaserCannon::Charging:

		m_currentLaserRadius = Clamp((m_currentActivationTime / m_activationTime) * m_laserRadius, 0.0f, m_laserRadius);

		m_chargingSphere.setPosition(dir);
		//m_chargingSphere.lookAt(lookDir);
		m_chargingSphere.setScale(m_currentLaserRadius);

		m_currentActivationTime += (float)dt;
		if (m_currentActivationTime >= m_activationTime)
		{
			m_currentState = LaserState::Fiering;
		}
		break;

	case LaserCannon::Fiering:

		m_laser.setPosition(dir);
		//m_laser.lookAt(lookDir);
		m_currentLaserRadius = m_laserRadius;
		shoot(dt);
		break;

	case LaserCannon::Deactivating:

		m_laser.setPosition(dir);
		//m_laser.lookAt(lookDir);
		m_currentLaserRadius = (1.0f - (m_currentDeactivationTime / m_deactivationTime)) * m_laserRadius;

		shoot(dt);

		m_currentDeactivationTime += (float)dt;
		if (m_currentDeactivationTime >= m_deactivationTime)
		{
			m_currentState = LaserState::Inactive;
		}
		break;

	case LaserCannon::Inactive:
		m_laserParticles->setEmitingState(false);
		break;

	}
}


DirectX::BoundingBox LaserCannon::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}



bool LaserCannon::isActive() const
{
	return m_currentState != LaserState::Inactive;
}

void LaserCannon::activate()
{
	m_chargingSphere.setScale(0.0f);
	m_currentLaserRadius = 0.0f;
	m_currentActivationTime = 0.0f;
	m_currentState = LaserState::Charging;

	if (isHost())
	{
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Activate, ClientToServer::Clients);
		msg.send();
	}
}

void LaserCannon::deactivate()
{
	if (isActive())
	{
		m_laserParticles->setEmitingState(false);
		m_currentDeactivationTime = 0.0f;
		m_currentState = LaserState::Deactivating;

		if (isHost())
		{
			ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Deactivate, ClientToServer::Clients);
			msg.send();
		}
	}
}

void LaserCannon::stop()
{
	m_laserParticles->setEmitingState(false);
	m_chargingSphere.setScale(0.0f);
	m_currentLaserRadius = 0.0f;
	m_currentState = LaserState::Inactive;

	if (isHost())
	{
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Stop, ClientToServer::Clients);
		msg.send();
	}
}

void LaserCannon::setOrientation(const float3& forwardDir, const float3& rightDir)
{
	m_forwardDir = forwardDir;
	m_rightDir = rightDir;
}