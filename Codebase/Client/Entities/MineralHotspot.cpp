#include "pch.h"
#include "MineralHotspot.h"
#include "Scene.h"

void MineralHotspot::_draw(const float4x4& matrix)
{
}

void MineralHotspot::_update(double dt)
{
	if (SceneItem::isLinked()) {
		Scene& scene = *getScene();
		// Check hotspot integrity
		float mineralQuantity = 0;
		std::function<void(MCVoxel, float)> func = [&](MCVoxel voxel, float distanceFromCenter)
		{
			mineralQuantity += voxel.getComponent(VoxelSubType::Mineral) / 255.f;
		};
		scene.m_mc->forEachVoxelInVolume(getPosition(), m_radius, func);
		// delete if too few minerals
		float minimumMinerals = round(m_mineralQuantityFromStart * m_minimumQuantityPerc);
		if (mineralQuantity < minimumMinerals)
			markForDeletion();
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
		std::function<void(MCVoxel&, float)> func = [&](MCVoxel& voxel, float distanceFromCenter)
		{
			UINT8 bedrock = voxel.getComponent(VoxelSubType::Bedrock);
			UINT8 remainingMass = voxel.getMass() - bedrock;
			voxel.clear();
			voxel.setComponent(VoxelSubType::Bedrock, bedrock); // keep bedrock
			voxel.setComponent(VoxelSubType::Mineral, remainingMass); // replace all other types to minerals.
			m_mineralQuantityFromStart += remainingMass / 255.f;
		};
		scene.m_mc->forEachVoxelInVolume(getPosition(), m_radius, func);
	}
}

MineralHotspot::MineralHotspot() : GameObject(Identifier::GetClassID<MineralHotspot>(), PhysicsType::None)
{

}
