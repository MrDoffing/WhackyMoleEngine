#include "Headers/LightRendering.hlsli"
#include "Headers/ShadowMapping.hlsli"

struct v2p
{
    float4 hPos : SV_POSITION;
    float2 uv : TEXCOORD;
};

cbuffer ClientSize : register(b0)
{
    float4 cb_size;
};

cbuffer LightData : register(b2)
{
    Spotlight cb_light;
}
cbuffer camBuffer : register(b3)
{
    CameraMatrices cb_camMatrices;
};
cbuffer ProjectionProperties : register(b4)
{
    FrustumProperties cb_frustum;
};
cbuffer VolymetricLightSettings : register(b5)
{
    VolymetricLightSettings cb_vls;
};

/* Deferred Textures
* [0] Albedo, [1] Normal, [2] Roughness, [3] Metallicness, [4] Emission, [5] ViewPosition, [6] Refraction
*/
Texture2D tex_maps[7] : register(t0);
Texture2D tex_shadow : register(t11);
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
    
    Spotlight light = cb_light;
    float3 toLight = light.position - vpos;
    float distanceToLight = length(toLight);
    toLight /= distanceToLight;
    float angle = acos(dot(-toLight, light.direction));
    if (distanceToLight < light.radius && angle < light.angle) // skip light calculation if outside bounding sphere or if angle is greater than threshold
    {
        float3 lightViewPos = mul(float4(vpos, 1), light.viewMat).xyz; // view position
        float4 shadowMapPosH = mul(float4(lightViewPos, 1.f), cb_camMatrices.projMatrix);
        shadowMapPosH.xyz /= shadowMapPosH.w;
        float2 shadowMapUV = shadowMapPosH.xy * 0.5f + float2(1, 1) * 0.5f;
        shadowMapUV.y = 1 - shadowMapUV.y; // flip Y uv
        float pixelDepth = lightViewPos.z;
        float shadowMapDepth = linearizeDepth(tex_shadow.Sample(smp, shadowMapUV).x, cb_frustum) + SHADOW_BIAS;
        if(pixelDepth < shadowMapDepth)
            col += lighting_PBR_spotlight(light, vpos, vnormal, albedo, roughness, metallicness);
    }
    col *= exp(-length(vpos.xyz) * cb_vls.absorbptionCoefficient_toEye);
    return float4(col, 1);
}