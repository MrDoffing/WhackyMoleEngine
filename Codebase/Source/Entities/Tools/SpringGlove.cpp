#include "pch.h"
#include "SpringGlove.h"
#include "Scene.h"


bool SpringGlove::punchHit(float dt)
{
	bool hit = false;

	m_hitCheckTimer -= dt;
	if (m_hitCheckTimer <= 0.f)
	{
		m_hitCheckTimer = m_hitCheckInterval;

		if (isHost())
		{
			Camera& camera = Graphics::getInstance()->getActiveCamera();
			PlayerClient& player = getScene()->getPlayer();
			ClientID ownerId = player.getClientId();
			float3 camDir = camera.getForward();

			float3 startPos = getPosition() + player.getRight() * 0.3f;
			float3 endPos = startPos + float3(camDir.x, 0.f, camDir.z) * m_punchCurrentRange;

			float3 knockback = float3(camDir.x, 0.5f, camDir.z);
			knockback.Normalize();
			knockback *= m_punchKnockback;

			m_debugDamageArea.setPosition(startPos);
			m_debugDamageArea.lookTo(float3(camDir.x, 0.f, camDir.z));

			// damage players
			const std::vector<std::shared_ptr<PlayerState>>& players = *getScene()->getGameObjects<PlayerState>();
			for (int i = 0; i < players.size(); i++)
			{
				float3 playerPos = players[i]->getPlayerObject()->getPosition();
				if (SphereCylinderIntersection(startPos, endPos, m_punchRadius, playerPos, 0.5f))
				{
					if (players[i]->getClientId() != ownerId)
					{
						players[i]->dealDamage(m_punchDamage, ownerId, NetShared::DamageType::Pickaxe, knockback);
						hit = true;
					}
				}
			}

		}
	}

	return hit;
}

void SpringGlove::setState(State state)
{
	m_state = state;
}

float SpringGlove::springAnimation(float x)
{
	const float k = 25.f;
	float y = 1 - powf(2.71828f, -k * x);
	y = Clamp(y, 0.f, 1.0f);

	return y;
}

void SpringGlove::onInternalMessage(int type, DataStream& message)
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
		case InternalMessage::Transform: {
			message >> m_syncPosition >> m_syncRotation >> m_punchCurrentRange;
			m_syncMessageReceived = true;
			break;
		}
	}
}

void SpringGlove::_draw(const float4x4& matrix)
{
	m_springMesh.draw();
	m_boxingGloveMesh.draw();

	// Draw debug
	//m_debugDamageArea.setScale(float3(m_punchRadius, m_punchRadius, m_punchCurrentRange));
	//if (m_state == State::BoxingGlovePunch)
	//	m_debugDamageArea.draw();
}

SpringGlove::SpringGlove() : GameObject(Identifier::GetClassID<SpringGlove>(), PhysicsType::None)
{
	m_boxingGlovePunch.setSound("boxingPunch");
	m_springBoing.setSound("spring");

	m_springMesh.load("spring.fbx");
	m_boxingGloveMesh.load("boxing_glove.fbx");
	m_debugDamageArea.load("cone.fbx");
}

SpringGlove::~SpringGlove()
{
}

void SpringGlove::init(ClientID clientIdOwner)
{
	m_owner = clientIdOwner;

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Init, NetworkMessageDestination::Clients);
		msg << clientIdOwner;
		msg.send();
	}
}

void SpringGlove::update(float dt)
{

	NetworkObjectIdentifier::collectMessages();

	float3 pos = getPosition();
	float3 forward = getForward();

	// Spring
	m_springMesh.setScale(float3(1.0f, 1.0f, m_punchCurrentRange * m_springScaleFactor));
	m_springMesh.setPosition(pos);
	m_springMesh.lookTo(forward);

	// Boxing glove
	m_boxingGloveMesh.setPosition(pos + forward * m_punchCurrentRange);
	m_boxingGloveMesh.lookTo(forward);

	if (isHost())
	{
		if (m_syncTimer.update()) {
			ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Transform, NetworkMessageDestination::Clients, false);
			msg << getPosition();
			msg << getRotation();
			msg << m_punchCurrentRange;
			msg.send();
		}

		switch (m_state)
		{

		case State::Idle:
			break;

		case State::BoxingGlovePunching:
			if (m_boxingGlovePunchTimer < m_boxingGlovePunchDuration) {
				m_boxingGlovePunchTimer += dt;

				float progress = m_boxingGlovePunchTimer / m_boxingGlovePunchDuration;
				m_punchCurrentRange = springAnimation(progress) * m_punchMaxRange;

				if (punchHit(dt))
					m_boxingGlovePunch.play();
			}
			else {
				m_boxingGlovePunchTimer = 0.f;
				setState(State::BoxingGloveRetracting);
			}
			break;

		case State::BoxingGloveRetracting:
			if (m_boxingGloveRetractTimer < m_boxingGloveRetractDuration) {
				m_boxingGloveRetractTimer += dt;

				float progress = Clamp(1 - m_boxingGloveRetractTimer / m_boxingGloveRetractDuration, 0.0f, 1.0f);
				m_punchCurrentRange = springAnimation(progress) * m_punchMaxRange;
			}
			else {
				m_boxingGloveRetractTimer = 0.f;
				setState(State::Idle);
				getScene()->getPlayer().resetDigAnim();
			}
			break;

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
		}
	}
}

DirectX::BoundingBox SpringGlove::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void SpringGlove::punch()
{
	m_punchCurrentRange = 0.f;
	m_springBoing.play();
	setState(State::BoxingGlovePunching);
}

bool SpringGlove::isIdle()
{
	return m_state == State::Idle;
}
