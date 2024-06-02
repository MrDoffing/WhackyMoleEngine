#include "Common.hlsli"

#ifndef __SHADOW_MAPPING_HLSLI__
#define __SHADOW_MAPPING_HLSLI__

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

#endif // __SHADOW_MAPPING_HLSLI__