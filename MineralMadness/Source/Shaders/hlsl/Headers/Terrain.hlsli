#include "common.hlsli"

#ifndef __Terrain_hlsli__
#define __Terrain_hlsli__

#define NR_DIGGHOLES = 20;
#define NR_VOXEL_COMPONENTS 4
#define SHADOW_BIAS 0.01f

//float dynamicBias(Texture2D shadowTex, float3 texelNormal, float3 lightNormal, float lightViewZ)
//{
//    float bias = tan(abs(dot(texelNormal, lightNormal))) * 0.5f;
//    int shadowWidth, shadowHeight;
//    shadowTex.GetDimensions(shadowWidth, shadowHeight);
//    float camWidth = tan(cb_fieldOfView / 2.f) * 2 * cb_aspectRatio * lightViewZ;
//    bias *= camWidth / shadowWidth;
//    return bias;
//}

#endif // __Terrain_hlsli__