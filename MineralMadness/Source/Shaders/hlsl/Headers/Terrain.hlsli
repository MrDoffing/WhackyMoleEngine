#include "common.hlsli"
#include "math.hlsli"

#ifndef __Terrain_hlsli__
#define __Terrain_hlsli__

#define NR_DIGGHOLES 60
#define NR_VOXEL_COMPONENTS 8
#define MAX_LAYERS 10   // increase causes crash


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