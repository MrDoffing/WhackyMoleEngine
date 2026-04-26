#pragma once
#include "DataStream.h"

enum class VoxelSubType : UINT8 {
	Bedrock, // indestructable
	Dirt,
	Dirt_H1,
	Dirt_H2,
	Dirt_H3,
	Dirt_H4,
	Mineral,
	Foam,
	LENGTH
};
class VoxelBitMask {
public:
	std::bitset<(int)VoxelSubType::LENGTH> mask;
	bool operator[](const VoxelSubType& voxel) const { return mask[(int)voxel]; }
	bool operator[](size_t idx) const { return mask[idx]; }
	VoxelBitMask& operator+(const VoxelSubType& voxel) { mask.set((int)voxel, true); return *this; }
	VoxelBitMask& operator-(const VoxelSubType& voxel) { mask.set((int)voxel, false); return *this; }
	VoxelBitMask& operator<<(const VoxelSubType& voxel) { mask.set((int)voxel, true); return *this; }
	VoxelBitMask& operator>>(const VoxelSubType& voxel) { mask.set((int)voxel, false); return *this; }
	size_t toULLong() const { return mask.to_ullong(); }
	size_t operator()() const { return toULLong(); }
	static VoxelBitMask Full() { VoxelBitMask bitmask; bitmask.mask.flip(); return bitmask; }
	static VoxelBitMask Empty() { return VoxelBitMask(); }
	static VoxelBitMask FullExceptBedrock() { return VoxelBitMask::Full() - VoxelSubType::Bedrock; }
};

struct MCVoxel {
private: /* PRIVATE MEMBERS */
	UINT8 mass; // sum of sub-components
	UINT8 components[(UINT8)VoxelSubType::LENGTH];

private: /* PRIVATE FUNCTIONS */
	void updateMassFromComponents();
public: /* PUBLIC FUNCTIONS */
	UINT8 getMass() const;
	UINT8 getComponent(VoxelSubType type) const;
	UINT8 getComponents(VoxelBitMask voxelMask) const;
	void setComponent(VoxelSubType type, UINT8 value);
	void clear();
	static MCVoxel Fill(VoxelSubType type);
	static MCVoxel Blend(const MCVoxel& v1, const MCVoxel& v2, float f);
	void setMassAndKeepProportions(UINT8 value);
	void destroy(UINT8 value, const VoxelBitMask& voxelMask = VoxelBitMask::FullExceptBedrock());

	static const MCVoxel Empty;

	MCVoxel();
};

//--ServerToClient::Message
inline DataStream& operator << (DataStream& packet, const VoxelBitMask& data)
{
	packet << data.toULLong();
	return packet;
}
inline DataStream& operator >>(DataStream& packet, VoxelBitMask& data)
{
	size_t i;
	packet >> i;
	data.mask = i;
	return packet;
}