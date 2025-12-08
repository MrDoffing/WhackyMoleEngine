#pragma once

enum class VoxelSubType : UINT8 {
	Bedrock, // indestructable
	Dirt,
	Mineral,
	Foam,
	LENGTH
};
struct MCVoxel {
private: /* PRIVATE MEMBERS */
	UINT8 mass; // sum of sub-components
	UINT8 components[(UINT8)VoxelSubType::LENGTH];
	int protectionCounter = 0;

private: /* PRIVATE FUNCTIONS */
	void updateMassFromComponents();
public: /* PUBLIC FUNCTIONS */
	UINT8 getMass() const;
	UINT8 getComponent(VoxelSubType type) const;
	void setComponent(VoxelSubType type, UINT8 value);
	void clear();
	static MCVoxel Fill(VoxelSubType type);
	static MCVoxel Blend(const MCVoxel& v1, const MCVoxel& v2, float f);
	void setMassAndKeepProportions(UINT8 value);
	void destroy(UINT8 value);
	void place(UINT8 value, VoxelSubType type);

	void modifyProtection(int protectionModifier);
	bool isProtected() const;

	static const MCVoxel Empty;

	MCVoxel();
};