#include "pch.h"
#include "MCVoxel.h"

void MCVoxel::updateMassFromComponents()
{
	UINT8 m = 0;
	for (size_t i = 0; i < (UINT8)VoxelSubType::LENGTH; i++) {
		UINT8 n = components[i];
		m = (n <= 255 - m ? m + n : 255); // dont overflow
	}
	mass = m;
}

UINT8 MCVoxel::getMass() const
{
	return mass;
}

UINT8 MCVoxel::getComponent(VoxelSubType type) const
{
	return components[(UINT8)type];
}

UINT8 MCVoxel::getComponents(VoxelBitMask voxelMask) const {
	UINT8 mass = 0u;
	for (size_t i = 0; i < voxelMask.mask.size(); i++)
		if (voxelMask[i])
			mass += components[i];
	return mass;
}

void MCVoxel::setComponent(VoxelSubType type, UINT8 value)
{
	UINT8 massWithoutComponent = mass - components[(UINT8)type];
	UINT8 clampedValue = min(value, 255 - massWithoutComponent); // sum of components may not be more than 255.
	components[(UINT8)type] = clampedValue;
	mass = massWithoutComponent + clampedValue;
}

void MCVoxel::clear()
{
	memset(components, 0, sizeof(UINT8) * (UINT64)VoxelSubType::LENGTH);
	mass = 0;
}

MCVoxel MCVoxel::Fill(VoxelSubType type)
{
	MCVoxel ret;
	ret.setComponent(type, 255);
	return ret;
}

MCVoxel MCVoxel::Blend(const MCVoxel& v1, const MCVoxel& v2, float f)
{
	MCVoxel ret;
	for (size_t i = 0; i < (UINT8)VoxelSubType::LENGTH; i++)
		ret.setComponent((VoxelSubType)i, Lerp<UINT8>(v1.components[i], v2.components[i], f));
	return ret;
}

void MCVoxel::setMassAndKeepProportions(UINT8 value)
{
	if (mass != 0) {
		float modifier = (float)value / mass;
		for (size_t i = 0; i < (UINT8)VoxelSubType::LENGTH; i++)
			setComponent((VoxelSubType)i, Clamp<UINT8>((UINT8)round(components[i] * modifier), 0u, 255u));
	}
	else {
		// empty voxel gets filled by dirt
		setComponent(VoxelSubType::Dirt, value);
	}
}

void MCVoxel::destroy(UINT8 value, const VoxelBitMask& voxelMask)
{
	UINT8 destructableMass = getComponents(voxelMask);
	if (destructableMass != 0) {
		UINT8 destructedMass = (value <= destructableMass ? destructableMass - value : 0); // subtract but clamp at zero.
		float modifier = (float)destructedMass / destructableMass;
		for (size_t i = 0; i < (UINT8)VoxelSubType::LENGTH; i++) {
			if (voxelMask[i]) {
				setComponent((VoxelSubType)i, (UINT8)round(components[i] * modifier));
			}
		}
	}
}

MCVoxel::MCVoxel()
{
	// Empty as default
	clear();
}
