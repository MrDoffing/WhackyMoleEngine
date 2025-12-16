#include "pch.h"
#include <numeric>
#include "MagneticBomb.h"
#include "Graphics.h"
#include "Profiler.h"
#include "Physics.h"
#include "Scene.h"
#include "MineralDrop.h"
#include "GamePadHandler.h"
#include "MineralShard.h"
#include "Powerup.h"
#include "Worm.h"
#include "DecorationObject.h"
#include "ExtendedSTL.h"
#include "MagneticField.h"
#include "BotPlayer.h"
#include "Mineral.h"

void MagneticBomb::setHeld(bool held)
{
	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::IsHeld, NetworkMessageDestination::Clients);
		msg << held;
		msg.send();
	}
}

MagneticBomb::State MagneticBomb::getState() const
{
	return m_state;
}

MagneticBomb::MagneticBomb() : GameObject(Identifier::GetClassID<MagneticBomb>(), PhysicsType::Dynamic)
{
	InitPhysics();

	m_flashPoint = 0.5f;

	m_mesh.load("MagneticBomb.fbx");
	m_mesh.setScale(m_scale * 0.5f);

	m_explosionSound.setSound("magneticField");
	//m_fuseSound.setSound("fuse");

	m_color = float3(1);
	m_currentColor = m_color;
	m_flashColor = float3(1.0f, 0.25f, 0.25f);

	Taggable::attachTag(Tag::Tag_Pushable);
	Taggable::attachTag(Tag::Tag_TerrainCollision);
}

void MagneticBomb::setMeshName(std::string name)
{
	m_mesh.load(name);
}

void MagneticBomb::InitPhysics()
{
	float3 material(5, 5, 0.7f);
	physx::PxFilterData filterData(FilterGroups::ALL, 0, 0, 0);
	physx::PxFilterData queryFilterData(FilterGroups::GROUP1 | FilterGroups::GROUP3, 0, 0, 0);
	attachSphere(float3(), DirectX::SimpleMath::Quaternion(), m_scale * m_meshRadius, material, false, true, false, filterData, queryFilterData);
	setMass(100);
}

// Function to generate points on a unit sphere
std::vector<float3> generatePointsOnSphere(int numPoints) {
	std::vector<float3> points;
	points.reserve(numPoints);

	// The golden angle in radians
	const float goldenAngle = static_cast<float>(M_PI) * (3.0f - std::sqrtf(5.0f));

	for (int i = 0; i < numPoints; i++) 
	{
		const float theta = goldenAngle * i;               // Calculate the angle for the current point
		const float z = 1.0f - (2.0f * i) / (numPoints - 1); // Map i to the interval [-1, 1] for the z-coordinate
		const float radius = std::sqrt(1.0f - powf(z, 2));       // Calculate the radius of the circle at this z

		const float x = radius * std::cos(theta);          // Convert polar coordinates to Cartesian (x, y, z)
		const float y = radius * std::sin(theta);

		points.emplace_back(x, y, z);         // Store the point
	}

	return points;
}

float3 MagneticBomb::calcColor()
{
	float3 color = { 0.6f, 0.5f, 1.f };

	// m_colorFromMinerals already has color from shards

	// color from minerals
	for (auto& weak_mineral : m_targetMinerals)
	{
		if (auto mineral = weak_mineral.lock(); mineral)
		{
			m_colorFromMinerals += mineral->getColor();
			m_nrColorFromMinerals++;
		}
	}
	color += m_colorFromMinerals;
	color /= m_nrColorFromMinerals + 1.f;

	// reset
	m_colorFromMinerals = {};
	m_nrColorFromMinerals = 0;
	return color;
}

void MagneticBomb::_draw(const float4x4& matrix)
{
	m_mesh.draw(matrix);

	if (m_state == State::Exploded || m_state == State::Gather)
	{
		DebugDrawLineBatch batch;

		// draw field sphere
		const std::string mesh = "smoothsphere.fbx";
		const float3 color = calcColor();

		const float4x4 fieldScaleMatrix = float4x4::CreateScale(getScale() * calcFieldScale());
		const float4x4 fieldMatrix = fieldScaleMatrix * getRotationMatrix() * getTranslateMatrix();

		Graphics::getInstance()->debugDraw_magneticField(mesh, fieldMatrix, color);

		// draw ingoing lines
		constexpr int nrLines = 150;
		constexpr float lineLength = 0.1f;
		std::vector<float3> pointsOnSphere = generatePointsOnSphere(nrLines);
		const float4x4 nonRotMatrix = fieldScaleMatrix * getTranslateMatrix();
		for (int i = 0; i < nrLines; i++)
		{
			const float3 point = float3::Transform(pointsOnSphere[i], nonRotMatrix);
			const float time = (float)m_stateTimer.getTimePassed() + i * 2.f / (float)nrLines;
			const float interpolateValue = fmodf(time, 1.f);
			const float3 pointOut = Lerp(point, getPosition(), interpolateValue);
			const float3 pointIn = Lerp(point, getPosition(), max(interpolateValue - lineLength, 0.f));
			batch.add(pointOut, pointIn, color);
		}

		// draw damaging effect (currently just minerals)
		if (m_damageVisualCueTimer.getActive())
		{
			for (const auto weak_mineral : m_targetMinerals)
			{
				if (auto mineral = weak_mineral.lock(); mineral)
					batch.add(getPosition(), mineral->getPosition(), float3(0.8f, 0.f, 0.9f));
			}
			batch.draw();
		}
	}
	else
	{
		constexpr float minVal = 0.065f;
		constexpr float maxVal = 0.073f;
		constexpr float speed = 3.f;

		float scaleVal = Map(1.f - abs(sin(m_holdFieldTime * speed)), 0.f, 1.f, minVal, maxVal);
		float4x4 smallMatrix = float4x4::CreateScale(scaleVal);

		Graphics::getInstance()->debugDraw_magneticField("smoothsphere.fbx", smallMatrix * matrix, float3(0.6f, 0.5f, 1.f) * 0.3f);
	}
}

void MagneticBomb::explode()
{
	m_state = State::Exploded;
	
	m_tickDamageTimer.start();
	m_stateTimer.start(m_explodingDuration);
	m_explosionSound.play();
	setColor(float3(0.7f, 0.7f, 1.f));
}

DirectX::BoundingBox MagneticBomb::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void MagneticBomb::init(ClientID clientIdOwner)
{
	m_owner = clientIdOwner;

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Init, NetworkMessageDestination::Clients);
		msg << clientIdOwner;
		msg.send();
	}
}

void MagneticBomb::ignite()
{
	m_state = State::Ignited;
	m_stateTimer.start(m_detonationCountdown);

	//m_fuseSound.setPosition(getPosition());
	//m_fuseSound.play();

	if (isHost())
	{
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Ignite, NetworkMessageDestination::Clients);
		msg << m_detonationCountdown;
		msg.send();
	}
}

void MagneticBomb::ignite(float detonationTime)
{
	m_detonationCountdown = detonationTime;
	ignite();
}

void MagneticBomb::update(float dt)
{
	NetworkObjectIdentifier::collectMessages();
	if (isHost())
	{
		if (isPhysicsActive())
		{
			Transformation::setPosition(getActorPosition());
			Transformation::setRotation(getActorRotation());
		}

		// sync transform
		if (m_syncTimer.update())
		{
			constexpr bool reliable = false;
			ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Transform, NetworkMessageDestination::Clients, reliable); // not reliable
			msg << getPosition();
			msg << getRotation();
			msg.send();
		}
	}
	else
	{
		if (m_syncMessageReceived) {
			// interpolate position
			const float3 desiredPosition = m_syncPosition;
			const float3 currentPosition = getPosition();
			move((desiredPosition - currentPosition) * (1.f - powf(0.000001f, dt)));

			// interpolate rotation
			setRotation(DirectX::SimpleMath::Quaternion::Lerp(getRotation(), m_syncRotation, 1.f - powf(0.000001f, dt)));
		}
	}

	switch (m_state)
	{
	case State::Idle:
	{
		updateIdle(dt);
		break;
	}
	case State::Ignited:
	{
		updateIgnited(dt);
		break;
	}
	case State::Exploded:
	{
		updateExploded(dt);
		break;
	}
	case State::Gather:
	{
		updateGather(dt);
		break;
	}
	default:
		ErrorLogger::logError("Undefined Magnetic bomb state");
	}

}

void MagneticBomb::setColor(float3 c)
{
	m_color = c;
	m_currentColor = c;
}

float3 MagneticBomb::getColor() const
{
	return m_color;
}

ClientID MagneticBomb::getOwner() const
{
	return m_owner;
}

float MagneticBomb::getDetonationTime() const
{
	return m_detonationCountdown;
}

bool MagneticBomb::getExploded() const
{
	return m_state == State::Exploded;
}

float MagneticBomb::getFuseTimer() const
{
	return (float)m_stateTimer.getTimePassed();
}

void MagneticBomb::onInternalMessage(int type, DataStream& message)
{
	InternalMessage msgType = static_cast<InternalMessage>(type);
	switch (msgType)
	{
	case InternalMessage::Init: {
		ClientID clientIdOwner;
		int type;
		message >> clientIdOwner >> type;
		init(clientIdOwner);
		break;
	}
	case InternalMessage::Ignite: {
		float detonationTime;
		message >> detonationTime;
		ignite(detonationTime);
		break;
	}
	case InternalMessage::Transform: {
		message >> m_syncPosition >> m_syncRotation;
		m_syncMessageReceived = true;
		break;
	}
	case InternalMessage::IsHeld: {
		bool isHeld;
		message >> isHeld;
		setHeld(isHeld);
		break;
	}
	case InternalMessage::Explode: {
		float3 explosionPosition;
		message >> explosionPosition;
		setPosition(explosionPosition);
		explode();
		break;
	}
	}
}

// comment: So no one else spends way too much time debugging this again. Standard player is red, so flash does work even though it looks like it doesn't.
void MagneticBomb::updateFlash()
{
	if (m_flashTimer.getActive())
	{
		if (m_flashTimer.update())
		{
			m_currentColor = m_color;
			m_flashPoint /= 2.0f;
		}
	}
	else if (1.f - m_stateTimer.getTimeFrac() <= m_flashPoint)
	{
		m_currentColor = m_flashColor;
		m_flashTimer.start();
	}
	m_mesh.setColor(m_currentColor);
}

void MagneticBomb::seekMinerals()
{
	std::erase_if(m_targetMinerals, [](std::weak_ptr<Mineral>& ptr) {return ptr.expired(); });

	for (const auto& mineral : *getScene()->getGameObjects<Mineral>())
	{
		const bool isInRange = float3::Distance(getPosition(), mineral->getPosition()) < m_blastRadius;
		if (isInRange)
			xtd::uniquePushBack(m_targetMinerals, mineral, &std::weak_ptr<Mineral>::lock);	// compare weak_ptr.lock() == shared_ptr
	}

}

void MagneticBomb::updateMovement(float dt)
{
	const int nrTargets = (int)max(m_targetMinerals.size(), 1);
	physx::PxRigidDynamic* actor = static_cast<physx::PxRigidDynamic*>(getActor());

	actor->setActorFlag(physx::PxActorFlag::eDISABLE_GRAVITY, true);

	// drag / slowdown
	const physx::PxVec3 vel = actor->getLinearVelocity();
	const float dragCoefficient = 10;
	const float dragFactor = (1.f - (1.f / powf(2.f, (float)nrTargets))) * dt * dragCoefficient;
	const physx::PxVec3 drag = -vel * dragFactor;
	actor->addForce(drag, physx::PxForceMode::Enum::eVELOCITY_CHANGE);

	// appoach mean. had in mind a semi-boids kinda thing.
	if (nrTargets > 1)
	{
		const float3 sumPos = std::accumulate(m_targetMinerals.begin(), m_targetMinerals.end(), float3{ 0.f },
			[](float3 sum, const auto& element) {return element.lock()->getPosition() + sum; });
		const float3 meanPos = sumPos / (float)nrTargets;
		const float3 toMean = meanPos - getPosition();
		addForce(toMean * 1, physx::PxForceMode::Enum::eACCELERATION);
	}

	// hover 
	float3 flowVector = getScene()->m_mc->getDataFieldFlow(getPosition(), 2);
	addForce(flowVector * 1, physx::PxForceMode::Enum::eACCELERATION);
}

void MagneticBomb::applyTickDamage()
{
	Scene* scene = SceneItem::getScene();
	const float blastRadius = calcFieldScale();

	auto inRange = [position = getPosition(), radius = blastRadius](const float3& obj)
		{ return float3::Distance(obj, position) < radius; };

	for (auto& weakPtrMineral : m_targetMinerals)			// do i want targeted left? Yes, for the drawing 
	{
		if (std::shared_ptr<Mineral> sharedMineral = weakPtrMineral.lock())
		{
			if (inRange(sharedMineral->getPosition()))
			{

				if (getOwner() == Network::getInstance()->getClientId() && sharedMineral->getHealth() - getTickDamage() <= 0.f) {
					Network::getInstance()->getStatsManager().userStat_incrementDestroyedMineralsUsingBombs(1);
				}

				sharedMineral->takeDamage(getTickDamage(), CLIENT_ID_NULL);
			}
		}
	}

	for (auto& bot : *scene->getGameObjects<BotPlayer>())
	{
		if (inRange(bot->getBodyPosition()))
		{
			float3 knockback = bot->getBodyPosition() - getPosition();
			knockback.Normalize();
			bot->dealDamage(getTickDamage(), m_owner, NetShared::DamageType::Dynamite, knockback * m_knockbackStrength);
		}
	}

	if (isHost())
	{
		// damage Larry
		for (auto& worm : *scene->getGameObjects<Worm>())
			worm->damageSphere(getPosition(), blastRadius, getTickDamage(), Network::getInstance()->getClientId());
	}


	// todo: store positions of damaged entities in array for drawing
	m_damageVisualCueTimer.start();
}

void MagneticBomb::applyPlayerTickDamage()
{
	Scene* scene = SceneItem::getScene();
	const float blastRadius = calcFieldScale();

	// If player is within explosion radius
	float bombDistanceToPlayer = DirectX::SimpleMath::Vector3::Distance(scene->getPlayer().getCenterPosition(), getPosition());
	if (bombDistanceToPlayer <= blastRadius)
	{
		GP::getInstance()->startBombVibration(bombDistanceToPlayer);		// may want to adjust
		PlayerClient& player = scene->getPlayer();

		float3 knockback = player.getCenterPosition() - getPosition();
		knockback.Normalize();

		player.dealDamage(getTickDamage(), m_owner, NetShared::DamageType::Dynamite, knockback * m_knockbackStrength);
		Graphics::getInstance()->getCamera(0).shake(0.01f, 0.1f);
	}
}

float MagneticBomb::getTickDamage() const
{
	return m_blastDamage * (float)m_tickDamageTimer.getDuration();
}

void MagneticBomb::updateIdle(float dt)
{
	m_holdFieldTime += dt;
}

void MagneticBomb::updateIgnited(float dt)
{
	m_stateTimer.update();
	//m_fuseSound.setPosition(getPosition());

	updateFlash();

	if (m_stateTimer.getTriggered())
	{
		m_state = State::Exploded;
		explode();
	}
}

void MagneticBomb::updateExploded(float dt)
{
	seekMinerals();	 // for visual effect and movement
	m_tickDamageTimer.update();

	if (m_tickDamageTimer.getTriggered())
		applyPlayerTickDamage();
	if (isHost())
	{
		if (m_tickDamageTimer.getTriggered())
			applyTickDamage();

		updateMovement(dt); // after seekMinerals

		// gather shards
		const float fieldRadius = calcFieldScale();
		auto inRange = [position = getPosition(), radius = fieldRadius](const auto& obj)
			{ return float3::Distance(obj->getPosition(), position) < radius; };

		for (auto mineral : *getScene()->getGameObjects<MineralShard>())
		{
			if (inRange(mineral))
			{
				mineral->wakeUp();
				mineral->setVelocity({ 0.f,0.f,0.f });		// cancel gravity buildup
				float3 dir = getPosition() - mineral->getPosition();
				dir.Normalize();
				const float attractSpeed = 0.007f;
				mineral->move(dir * attractSpeed);			// bug: pulls through terrain. idea: check wall between first? Think audio does that

				m_colorFromMinerals += mineral->getColor().getRGB();
				m_nrColorFromMinerals++;
			}
		}
	}

	m_explosionSound.setPosition(getPosition());
	if (m_stateTimer.update())
	{
		m_state = State::Gather;
		m_blastDamage = 0;	// shouldn't call tickDamage, but just in case
		m_stateTimer.start(m_gatherDuration);
	}
}

void MagneticBomb::updateGather(float dt)
{
	if (isHost())
	{
		if (m_tickDamageTimer.getTriggered())
			applyTickDamage();

		seekMinerals();	 // for visual effect and movement
		updateMovement(dt); // after seekMinerals

		// gather shards
		auto inRange = [position = getPosition(), radius = m_gatherRadius](const auto& obj)	
			{ return float3::Distance(obj->getPosition(), position) < radius; };

		for (auto mineral : *getScene()->getGameObjects<MineralShard>())
		{
			if (inRange(mineral))
			{
				mineral->wakeUp();
				mineral->setVelocity({ 0.f,0.f,0.f });		// cancel gravity buildup
				float3 dir = getPosition() - mineral->getPosition();
				dir.Normalize();
				const float attractSpeed = 0.005f;
				mineral->move(dir * attractSpeed);			// bug: pulls through terrain. idea: check wall between first? Think audio does that

				m_colorFromMinerals += mineral->getColor().getRGB();
				m_nrColorFromMinerals++;
			}
		}
	}

	if (m_stateTimer.update())
	{
		m_explosionSound.stop();
		markForDeletion();
	}
}

// make field expand and retract as "explosion" starts and ends
float MagneticBomb::calcFieldScale() const
{
	auto easeOutBack = [](float x)
		{
			const float c1 = 1.70158f;
			const float c3 = c1 + 1;
			return 1 + c3 * powf(x - 1, 3) + c1 * powf(x - 1, 2);
		};	// https://easings.net/ todo: implement a utility header with these easing functions

	auto fieldRadius = [&](float lerpVal, float start, float middle, float end)
		{
			lerpVal = Clamp(lerpVal, 0.f, 1.f);
			constexpr float point0 = 0.2f;	// target of first expansion
			constexpr float point1 = 0.85f;	// start of retraction
			if (lerpVal < point0)
			{
				const float x = lerpVal / point0;	// map [0, point0] to [0, 1]
				return Map(easeOutBack(x), 0.f, 1.f, start, middle);
			}
			else if (lerpVal < point1)
			{
				const float x = Map(lerpVal, point0, point1, 0.f, 1.f);	// map [0, point0] to [0, 1]

				return (1 + 0.02f * sin(x * 20)) * middle;
			}
			else
			{
				const float x = Map(lerpVal, point1, 1.f, 1.f, 0.f);	// map [point1, 1] to [1, 0]
				return Map(easeOutBack(x), 1.f, 0.f, middle, end);
			}
		};
	if (m_state == State::Exploded)
	{
		return fieldRadius((float)m_stateTimer.getTimeFrac(), 0.f, m_blastRadius, m_gatherRadius / 2.f);
	}
	else if (m_state == State::Gather)
	{
		return fieldRadius((float)m_stateTimer.getTimeFrac(), m_gatherRadius / 2, m_gatherRadius, 0.f);
	}
	else
	{
		ErrorLogger::logError("Invalid state");
		return -1.f;
	}
}


