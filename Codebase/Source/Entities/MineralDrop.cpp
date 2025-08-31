#include "pch.h"
#include "MineralDrop.h"
#include "Physics.h"
#include "Graphics.h"
#include "Scene.h"

void MineralDrop::init(const InitParams& params)
{
	m_minerals = params.minerals;
	m_dropSource = params.dropSource;

	float scale = Map((float)params.minerals, MINERAL_SCALE_RANGE.x, MINERAL_SCALE_RANGE.y, SCALE_RANGE.x, SCALE_RANGE.y);
	scale = Clamp<float>(scale, SCALE_RANGE.x, SCALE_RANGE.y);
	Transformation::rescale(scale);
	m_sound_idle.setPosition(getPosition());
	m_sound_idle.play();

	m_particlesIdle = getScene()->createGameObject<ParticleSystem>();
	// update sparkle effect
	if (m_particlesIdle.get()) {
		m_particlesIdle->loadPreset("bagSparkle");
		m_particlesIdle->setPosition(getPosition());
		m_particlesIdle->setRotation(getRotation());
		m_particlesIdle->setScale(getScale());
	}

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)Message::Init, NetworkMessageDestination::Clients);
		msg << params;
		msg.send();
	}
}

MineralDrop::MineralDrop() : GameObject(Identifier::GetClassID<MineralDrop>(), PhysicsType::Static)
{
	m_mesh.load("Bag.fbx");
	m_mesh.setColor(float3(1000.f, 1000.f, 0.f));

	//// Setup hitbox
	//attachBox(float3(), DirectX::SimpleMath::Quaternion(), float3(0.3f, 0.3f, 0.3f), float3(0.5f, 0.5f, 0.5f));
	//setMass(10.0f);

	m_sound_pickup.setSound("bagPickup");
	m_sound_idle.setSound("bagIdle");
}

void MineralDrop::_draw(const float4x4& matrix)
{
	m_mesh.draw(matrix);
}

void MineralDrop::_update(double dt)
{
	if (!SceneItem::isLinked())
		return;
	Scene& scene = *getScene();

	updateAnimation(dt);

	if (isHost()) {
		// Find closest player within pickup range
		const auto& playerStates = *scene.getGameObjects<PlayerState>();
		std::shared_ptr<PlayerState> closestPlayer = nullptr;
		float closestDistance = PICKUP_RANGE;
		for (std::shared_ptr<PlayerState> playerState : playerStates)
		{
			if (playerState->isInitialized()) {
				I_Player& player = *playerState.get();
				GameObject& playerObj = *playerState->getPlayerObject();
				float distance = (playerObj.getPosition() - getPosition()).Length();
				if (player.isAlive() && distance < closestDistance)
				{
					closestDistance = distance;
					closestPlayer = playerState;
				}
			}
		}
		// collect for player
		if (closestPlayer) {
			closestPlayer->giveBagScore((int)m_minerals);
			if (Network::getInstance()->getClientId() == closestPlayer->getClientId()) // is local player
				playPickupSound();
			m_sound_idle.stop();
			markForDeletion();
		}
	}
}

void MineralDrop::onInternalMessage(int type, DataStream& message)
{
	Message msgType = (Message)type;
	switch (msgType)
	{
	case Message::Init: {
		InitParams params;
		message >> params;
		init(params);
	} break;
	default:
		break;
	}
}

DirectX::BoundingBox MineralDrop::getLocalBoundingBox() const
{
	return m_mesh.getLocalBoundingBox();
}

void MineralDrop::onDestruction()
{
	if (m_particlesIdle.get()) {
		m_particlesIdle->setEmitingState(false);
		m_particlesIdle->markForDeletion();
	}

	m_sound_idle.stop();
}

size_t MineralDrop::getMineralCount()
{
	return m_minerals;
}

void MineralDrop::updateAnimation(double dt)
{
	const float rotationSpeed = 1.0f;
	const float hoverSpeed = 1.0f;
	const float maxOffset = 0.05f;

	static float currentSin = 0.0f;
	currentSin += (float)dt * hoverSpeed;
	float3 hoverOffset = float3(0.f, sinf(currentSin), 0.f) * maxOffset;

	m_mesh.rotateByAxis(float3(0, 1, 0), (float)dt * rotationSpeed);
	m_mesh.setPosition(hoverOffset);
	if (m_particlesIdle)
		m_particlesIdle->setPosition(getPosition() + hoverOffset + float3(0.f, 0.2f, 0.f));
}

void MineralDrop::playPickupSound()
{
	m_sound_pickup.play();
}
