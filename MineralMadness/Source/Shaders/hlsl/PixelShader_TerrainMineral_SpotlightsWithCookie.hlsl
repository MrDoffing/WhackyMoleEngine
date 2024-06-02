#include "Headers/TerrainMineral.hlsli"
#include "Headers/LightRendering.hlsli"

struct v2p
{
    float4 hPos : SV_POSITION;
    float2 uv : TEXCOORD;
};

cbuffer ClientSize : register(b0)
{
    float4 cb_size;
};

#define SPOTLIGHTBATCH_COUNT 64
cbuffer LightData : register(b2)
{
    int cb_lightCount;
    float3 cb_padding;
    Spotlight cb_lights[SPOTLIGHTBATCH_COUNT];
}
cbuffer VolymetricLightSettings : register(b3)
{
    VolymetricLightSettings cb_vls;
};
cbuffer CameraProperties : register(b4)
{
    CameraProperties cb_camera;
}
cbuffer TerrainMineralProperties : register(b5)
{
    TerrainMineralProperties cb_terrainMineralProperties;
}

///* Deferred Textures
//* [0] Albedo, [1] Normal, [2] Roughness, [3] Metallicness, [4] Emission, [5] ViewPosition, [6] Refraction
//*/
//Texture2D tex_maps[7] : register(t0);
Texture2D tex_worldPosition : register(t0);
Texture2D tex_worldNormal : register(t1);
Texture2D tex_cookie : register(t2);
SamplerState smp : register(s0);

float4 main(v2p ip) : SV_TARGET
{
    float2 uv = ip.hPos.xy / cb_size.xy;

    float3 wPos = tex_worldPosition.Sample(smp, uv).xyz;
    float3 wNormal = tex_worldNormal.Sample(smp, uv).xyz;

    float3 albedo = cb_terrainMineralProperties.color;
    float roughness = 0.5f;
    float metallicness = 0.0;

    float distToFrag = length(wPos.xyz - cb_camera.position.xyz);
    float3 toWorldFrag = (wPos.xyz - cb_camera.position.xyz) / distToFrag; // normalize

    float3 surfaceColor = float3(0, 0, 0);
    float3 depthColor = float3(0, 0, 0);
    for (int i = 0; i < cb_lightCount; i++)
    {
        Spotlight light = cb_lights[i];
        {
            float3 lightViewPos = mul(float4(wPos, 1), light.viewMat).xyz; // view position from light's perspective
            float2 cookieUV = lightViewPos.xy / lightViewPos.z; // normalize view position (depth = 1)
            cookieUV /= tan(light.angle); // map [-radius, radius] -> [-1, 1]
            cookieUV = cookieUV * 0.5f + 0.5f; // map [-1, 1] -> [0, 1]
            cookieUV.y = 1 - cookieUV.y; // flip Y
            float cookieFactor = tex_cookie.Sample(smp, cookieUV).x;

            float3 toLight = light.position - wPos;
            float distanceToLight = length(toLight);
            toLight /= distanceToLight;
            float angle = acos(dot(-toLight, light.direction));
            if (distanceToLight < light.radius && angle < light.angle) // skip light calculation if outside bounding sphere or if angle is greater than threshold
            {
                surfaceColor += lighting_PBR_spotlight(light, wPos, wNormal, albedo, roughness, metallicness) * cookieFactor;
            }
        }

        int steps = cb_terrainMineralProperties.sampleSteps;
        float stepDist = 1.f / steps;
        float preVal = 0.f;
        [unroll(10)]
        for (int i = 0; i < steps; i++) {
            float3 samplePos = wPos + toWorldFrag * stepDist * i;
            float distToLight = length(samplePos - light.position);
            float3 toLight = (light.position - samplePos) / distToLight;
            float sampleAngle = acos(dot(-toLight, light.direction));
            if (distToLight < light.radius && sampleAngle < light.angle) {
                float falloffFactor = 1 - pow(abs(sampleAngle / light.angle), light.falloffPower); // smooth light
                float val = sampleVoronoi(samplePos, cb_terrainMineralProperties);
                if (i != 0) {
                    float3 lightViewPos = mul(float4(samplePos, 1), light.viewMat).xyz; // view position from light's perspective
                    float2 cookieUV = lightViewPos.xy / lightViewPos.z; // normalize view position (depth = 1)
                    cookieUV /= tan(light.angle); // map [-radius, radius] -> [-1, 1]
                    cookieUV = cookieUV * 0.5f + 0.5f; // map [-1, 1] -> [0, 1]
                    cookieUV.y = 1 - cookieUV.y; // flip Y
                    float cookieFactor = tex_cookie.Sample(smp, cookieUV).x;

                    float area = (preVal + (val - preVal) * 0.5f) * stepDist;
                    float3 radiance = lightRadiance_limitedSquared(distToLight, light.intensity, light.color) * falloffFactor;
                    depthColor += area * cb_terrainMineralProperties.depthRadiance * radiance * albedo * cookieFactor;
                }
                preVal = val;
            }
        }
    }
    float3 color = float3(0, 0, 0);
    float viewAngleDot = saturate(dot(wNormal, -toWorldFrag));
    color = lerp(surfaceColor, depthColor, viewAngleDot);

    color *= exp(-distToFrag * cb_vls.absorbptionCoefficient_toEye);

    return float4(color, 1);
}