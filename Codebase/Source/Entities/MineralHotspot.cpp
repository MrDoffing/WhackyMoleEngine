#include "pch.h"
#include "MineralHotspot.h"
#include "Scene.h"
#include "UIEvents.h"

void MineralHotspot::_draw(const float4x4& matrix)
{
}

void MineralHotspot::_update(float dt)
{
	if (!SceneItem::isLinked())
		return;
	Scene& scene = *getScene();

	if (isHost()) {
		// Check hotspot integrity
		float mineralQuantity = 0;
		std::function<void(MCVoxel, float)> accumulateMineralQuantitiy = [&](MCVoxel voxel, float distanceFromCenter)
			{
				mineralQuantity += voxel.getComponent(VoxelSubType::Mineral) / 255.f;
			};
		scene.m_mc->forEachVoxelInVolume(getPosition(), m_radius, accumulateMineralQuantitiy);
		// delete if too few minerals
		float minimumMinerals = round(m_mineralQuantityFromStart * m_minimumQuantityPerc);
		if (mineralQuantity < minimumMinerals)
			markForDeletion();
	}
}

void MineralHotspot::onInternalMessage(int type, DataStream& message)
{
	Message msgType = (Message)type;
	switch (msgType)
	{
	case MineralHotspot::Init:
		float radius;
		message >> radius;
		init(radius);
		break;
	}
}

DirectX::BoundingBox MineralHotspot::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void MineralHotspot::init(float radius)
{
	m_radius = radius;
	if (SceneItem::isLinked()) {
		Scene& scene = *getScene();
		// Replace area with minerals
		m_mineralQuantityFromStart = 0.f; // keeps track of how many voxel that have minerals
		std::function<void(MCVoxel&, float)> transformToMineral = [&](MCVoxel& voxel, float distanceFromCenter)
			{
				UINT8 bedrock = voxel.getComponent(VoxelSubType::Bedrock);
				UINT8 remainingMass = voxel.getMass() - bedrock;
				voxel.clear();
				voxel.setComponent(VoxelSubType::Bedrock, bedrock); // keep bedrock
				voxel.setComponent(VoxelSubType::Mineral, remainingMass); // replace all other types to minerals.
				m_mineralQuantityFromStart += (float)remainingMass / 255.f;
			};
		scene.m_mc->forEachVoxelInVolume(getPosition(), m_radius, transformToMineral);

		//Generate event
		HotspotSpawnedEvent event;
		event.dispatch();
	}
	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((Message)Message::Init, NetworkMessageDestination::Clients);
		msg << radius;
		msg.send();
	}
}

MineralHotspot::MineralHotspot() : GameObject(Identifier::GetClassID<MineralHotspot>(), PhysicsType::None)
{

}
