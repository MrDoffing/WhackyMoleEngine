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
Texture2D tex_cookie : register(t10);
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
        /* SOFT SHADOW (need very high bias!) */ 
        //float2 shadowSize;
        //tex_shadow.GetDimensions(shadowSize.x, shadowSize.y);
        //float2 uvFrac = frac(shadowMapUV * shadowSize);
        //float2 shadowStep = float2(1, 1) / shadowSize;
        //float shadowMapDepthTop = linearizeDepth(tex_shadow.Sample(smp, shadowMapUV + float2(0, 1) * shadowStep).x) + SHADOW_BIAS;
        //float shadowMapDepthRight = linearizeDepth(tex_shadow.Sample(smp, shadowMapUV + float2(1, 0) * shadowStep).x) + SHADOW_BIAS;
        //float shadowMapDepthTopRight = linearizeDepth(tex_shadow.Sample(smp, shadowMapUV + float2(1, 1) * shadowStep).x) + SHADOW_BIAS;
        //float shadowCenter = pixelDepth < shadowMapDepth;
        //float shadowTop = pixelDepth < shadowMapDepthTop;
        //float shadowRight = pixelDepth < shadowMapDepthRight;
        //float shadowTopRight = pixelDepth < shadowMapDepthTopRight;
        //float softX1 = lerp(shadowCenter, shadowRight, uvFrac.x);
        //float softX2 = lerp(shadowTop, shadowTopRight, uvFrac.x);
        //float soft = lerp(softX1, softX2, uvFrac.y);
        //soft = 0.5f - cos(soft * 3.1415f) * 0.5f;
        float soft = pixelDepth < shadowMapDepth;
        
        float2 cookieUV = lightViewPos.xy / lightViewPos.z; // normalize view position (depth = 1)
        cookieUV /= tan(light.angle); // map [-radius, radius] -> [-1, 1]
        cookieUV = cookieUV * 0.5f + 0.5f; // map [-1, 1] -> [0, 1]
        cookieUV.y = 1 - cookieUV.y; // flip Y
        float cookieFactor = tex_cookie.Sample(smp, cookieUV).x;
                
        col += lighting_PBR_spotlight(light, vpos, vnormal, albedo, roughness, metallicness) * cookieFactor * soft;
    }
    col *= exp(-length(vpos.xyz) * cb_vls.absorbptionCoefficient_toEye);
    return float4(col, 1);
}