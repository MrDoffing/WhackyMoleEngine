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

	if (isHost()) {
		// Check if player is close enough to pick up the mineral drop
		const auto& playerStates = *scene.getGameObjects<PlayerState>();
		for (std::shared_ptr<PlayerState> playerState : playerStates)
		{
			if (playerState->isInitialized()) {
				I_Player& player = *playerState.get();
				GameObject& playerObj = *playerState->getPlayerObject();
				float distance = (playerObj.getPosition() - getPosition()).Length();
				if (player.isAlive() && distance < PICKUP_RANGE)
				{
					// Player is close enough to pick up the mineral drop
					player.giveBagScore((int)m_minerals);
					if (Network::getInstance()->getClientId() == player.getClientId()) // is local player
						playPickupSound();
					markForDeletion();
				}
			}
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

size_t MineralDrop::getMineralCount()
{
	return m_minerals;
}

void MineralDrop::playPickupSound()
{
	m_sound_pickup.play();
}
