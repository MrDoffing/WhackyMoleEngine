#include "common.hlsli"
#include "math.hlsli"

#ifndef __Terrain_hlsli__
#define __Terrain_hlsli__

#define NR_DIGGHOLES 60
#define MAX_LAYERS 10   // increase causes crash

#define VOXEL_COMPONENT_BEDROCK 0
#define VOXEL_COMPONENT_DIRT 1
#define VOXEL_COMPONENT_MINERAL 2
#define VOXEL_COMPONENT_FOAM 3
#define NR_VOXEL_COMPONENTS 4

/*
enum class VoxelSubType : UINT8 {
	Bedrock, // indestructable
	Dirt,
	Mineral,
	Foam,
	LENGTH
};

*/
struct TerrainInfo
{
    float4 diggHoles[NR_DIGGHOLES];
	float mapHeight;
    float maxLayers;
    float detailSetting;    // 1: on, 0: off.
    float coloringSetting;  // temp debug
    float4 displaceSpheres[20]; // players and bombs. xyz: pos, w: size
    //float padding;
};

#endif // __Terrain_hlsli__