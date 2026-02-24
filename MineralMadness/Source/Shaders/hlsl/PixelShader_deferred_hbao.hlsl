// HBAO+ (Horizon-Based Ambient Occlusion Plus) - inspired by NVIDIA HBAO+
// Directional sampling with distance falloff, no over-occlusion

#include "Headers/Common.hlsli"

#define NUM_DIRECTIONS 8
#define NUM_STEPS 4

struct v2p
{
    float4 hPos : SV_POSITION;
    float2 uv : TEXCOORD;
};

cbuffer ClientSize : register(b0)
{
    float4 cb_size;
};
cbuffer ProjectionProperties : register(b4)
{
    float cb_fieldOfView;
    float cb_aspectRatio;
    float cb_nearPlane;
    float cb_farPlane;
};
cbuffer HBAOBuffer : register(b3)
{
    float cb_radius;
    float cb_bias;
    float cb_powerExponent;
    float cb_aoMultiplier;
    float cb_falloffRadius;
    float cb_applyLimit;
    float2 cb_noiseScale;
};

Texture2D tex_normal : register(t0);
Texture2D tex_viewPosition : register(t1);
Texture2D tex_random : register(t6);
SamplerState smp : register(s0);

static const float PI = 3.14159265f;

float falloff(float distSq)
{
    float r2 = cb_falloffRadius * cb_falloffRadius;
    return saturate(distSq * (-1.0 / r2) + 1.0);
}

float computeAO(float3 P, float3 N, float3 S)
{
    float3 V = S - P;
    float VdotV = dot(V, V);
    float invLen = rsqrt(VdotV);
    float NdotV = dot(N, V) * invLen;
    return saturate(NdotV - cb_bias) * falloff(VdotV);
}

float2 rotateDirection(float2 dir, float2 cosSin)
{
    return float2(dir.x * cosSin.x - dir.y * cosSin.y, dir.x * cosSin.y + dir.y * cosSin.x);
}

float main(v2p ip) : SV_TARGET
{
    float2 uv = ip.uv;
    if (uv.x < cb_applyLimit)
        return 1.0;

    float3 P = tex_viewPosition.Sample(smp, uv).xyz;
    float3 N = tex_normal.Sample(smp, uv).xyz;

    float2 texSize;
    tex_viewPosition.GetDimensions(texSize.x, texSize.y);
    float radiusPixels = cb_radius * texSize.y / (P.z * 2.0 * tan(cb_fieldOfView * 0.5));
    radiusPixels = max(radiusPixels, 2.0);
    float stepSizePixels = radiusPixels / (NUM_STEPS + 1.0);

    float2 invResolution = float2(1.0, 1.0) / texSize;
    float2 randRot = tex_random.Sample(smp, frac(uv * cb_noiseScale)).xy;
    float randJitter = frac(sin(dot(floor(uv * texSize), float2(12.9898, 78.233))) * 43758.5453);

    float alpha = 2.0 * PI / NUM_DIRECTIONS;
    float AO = 0.0;

    [unroll]
    for (int dirIdx = 0; dirIdx < NUM_DIRECTIONS; ++dirIdx)
    {
        float angle = alpha * dirIdx;
        float2 direction = rotateDirection(float2(cos(angle), sin(angle)), randRot);
        float rayPixels = randJitter * stepSizePixels + 1.0;

        [unroll]
        for (int stepIdx = 0; stepIdx < NUM_STEPS; ++stepIdx)
        {
            float2 offset = round(rayPixels * direction) * invResolution;
            float2 sampleUV = uv + offset;
            float3 S = tex_viewPosition.Sample(smp, sampleUV).xyz;

            AO += computeAO(P, N, S);
            rayPixels += stepSizePixels;
        }
    }

    AO = AO * cb_aoMultiplier / (NUM_DIRECTIONS * NUM_STEPS);
    AO = saturate(1.0 - AO * 2.0);
    AO = pow(AO, cb_powerExponent);
    return AO;
}
