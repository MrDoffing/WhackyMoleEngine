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

/* Deferred Textures
* [0] Albedo, [1] Normal, [2] Roughness, [3] Metallicness, [4] Emission, [5] ViewPosition, [6] Refraction
*/
Texture2D tex_maps[7] : register(t0);
Texture2D tex_cookie : register(t10);
SamplerState smp : register(s0);

float4 main(v2p ip) : SV_TARGET
{
    float2 uv = ip.hPos.xy / cb_size.xy;
	// deferred maps
    float3 albedo = tex_maps[0].Sample(smp, uv).xyz;
    float3 vnormal = tex_maps[1].Sample(smp, uv).xyz;
    float roughness = tex_maps[2].Sample(smp, uv).x;
    float metallicness = tex_maps[3].Sample(smp, uv).x;
    //float4 emission = tex_maps[4].Sample(smp, uv);
    float3 vpos = tex_maps[5].Sample(smp, uv).xyz;
    //float refraction = tex_maps[6].Sample(smp, uv).x; // not used currently

    float3 toCam = normalize(-vpos.xyz);

    float3 col = float3(0, 0, 0);
    for (int i = 0; i < cb_lightCount; i++)
    {
        Spotlight light = cb_lights[i];
        float3 toLight = light.position - vpos;
        float distanceToLight = length(toLight);
        toLight /= distanceToLight;
        float angle = acos(dot(-toLight, light.direction));
        if (distanceToLight < light.radius && angle < light.angle) // skip light calculation if outside bounding sphere or if angle is greater than threshold
        {
            float3 lightViewPos = mul(float4(vpos, 1), light.viewMat).xyz; // view position
            float2 cookieUV = lightViewPos.xy / lightViewPos.z; // normalize view position (depth = 1)
            cookieUV /= tan(light.angle); // map [-radius, radius] -> [-1, 1]
            cookieUV = cookieUV * 0.5f + 0.5f; // map [-1, 1] -> [0, 1]
            cookieUV.y = 1 - cookieUV.y; // flip Y
            float cookieFactor = tex_cookie.Sample(smp, cookieUV).x;
                
            col += lighting_PBR_spotlight(light, vpos, vnormal, albedo, roughness, metallicness) * cookieFactor;
        }
    }
    col *= exp(-length(vpos.xyz) * cb_vls.absorbptionCoefficient_toEye);
    return float4(col, 1);
}