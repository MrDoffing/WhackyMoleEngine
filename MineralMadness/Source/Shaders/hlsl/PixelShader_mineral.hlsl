#include "Headers/Common.hlsli"
#include "Headers/Math.hlsli"
#include "Headers/LightRendering.hlsli"

struct DeferredViews
{
    float4 finalColor : SV_TARGET0;
    float4 albedo : SV_TARGET1;
    float4 vnormal : SV_TARGET2;
    float4 roughness : SV_TARGET3;
    float4 metallicness : SV_TARGET4;
    float4 emission : SV_TARGET5;
    float4 vposition : SV_TARGET6;
};

struct v2p
{
    float4 hPos : SV_Position;
    float4 vPos : VIEW_POSITION;
    float2 uv : TEXCOORD;
    float3 vNormal : NORMAL;
    float4 color : DIFFUSE; // Not actually used currently, this is the color baked in to the model vertices. Usually white.
    float roughness : ROUGHNESS;
    float metallicness : METALLICNESS;
    float localHeight : LOCALHEIGHT;

};

cbuffer screenSize : register(b0)
{
    float4 cb_screenSizes;
}
cbuffer objectBuffer : register(b2)
{
    float4 cb_color;
    float4 cb_refracSetting; // uv multiplier, sampleColorMultiplier, 
}
cbuffer VolymetricLightSettings : register(b3)
{
    VolymetricLightSettings cb_vls;
};
cbuffer ProjectionProperties : register(b4)
{
    FrustumProperties cb_frustum;
};
cbuffer globalBuffer : register(b13)
{
    GlobalBuffer cb_global;
}
Texture2D tex_maps[2] : register(t0); // 0: summarise color, 1: small depth
Texture2D tex_crystalMap : register(t4); // crystal normal map
SamplerState smp : register(s0);

float4 colorOld(v2p ip)
{
    float2 uv = ip.hPos.xy / cb_screenSizes.xy; // Get screen uv
    float3 uvBump = tex_crystalMap.Sample(smp, ip.uv * 2).xyz * 2 - 0.5; // Sample from normal map
    uvBump = normalize(uvBump) * cb_refracSetting.x;
    if (ip.vPos.z < linearizeDepth(tex_maps[1].Sample(smp, uv + uvBump.xy).x, cb_frustum))  // if sample offset is behind origin, it's safe to use
        uv += uvBump.xy;
    
    float3 color = tex_maps[0].Sample(smp, uv).xyz * 2;
    float3 modelColor = cb_color.xyz * ip.color.xyz * 1.65f;
    float lerpValue = dot(normalize(-ip.vPos.xyz), normalMapping(ip.vNormal.xyz, normalize(uvBump)));
    color = lerp(modelColor, lerp(modelColor * color, color, 0.2f), lerpValue * lerpValue * 0.75f);
    color *= exp(-length(ip.vPos.xyz) * cb_vls.absorbptionCoefficient_toEye);
    
    return float4(color, 1.f);
}

// adds 2:nd color
float4 colorNew(v2p ip)
{
    
    float2 uv = ip.hPos.xy / cb_screenSizes.xy; // Get screen uv
    float3 uvBump = tex_crystalMap.Sample(smp, ip.uv * 2).xyz * 2 - 0.5; // Sample from normal map
    float alpha = tex_crystalMap.Sample(smp, ip.uv * 2).w * 1.f;
    uvBump = normalize(uvBump) * cb_refracSetting.x;
    if (ip.vPos.z < linearizeDepth(tex_maps[1].Sample(smp, uv + uvBump.xy).x, cb_frustum))  // if sample offset is behind origin, it's safe to use
        uv += uvBump.xy;
    
    float3 refractionColor = tex_maps[0].Sample(smp, uv).xyz;
        
    const float generalMineralHeight = 0.15f; // 0.15f
    float modeColorInterpolationValue = saturate(ip.localHeight / generalMineralHeight);
    //modeColorInterpolationValue = stepify(modeColorInterpolationValue, 4);
    float3 compColor = ComplementaryColor(cb_color.xyz);
    
    float3 modelColor = ip.color.xyz * 1.f;
    modelColor *= lerp(cb_color.xyz, compColor, 1 - modeColorInterpolationValue);
        
    // combine refraction and local color
    float lerpValue = dot(normalize(-ip.vPos.xyz), normalMapping(ip.vNormal.xyz, normalize(uvBump)));
    float3 color = lerp(modelColor, lerp(modelColor * refractionColor, refractionColor, 0.2f), lerpValue * lerpValue * 0.95f * (1 -
    alpha * 1));
    color *= exp(-length(ip.vPos.xyz) * cb_vls.absorbptionCoefficient_toEye);
    
    return saturate(float4(color, 1.f) * 0.8);
}

DeferredViews main(v2p ip)
{
    DeferredViews output;
    
    float3 camToPoint = ip.vPos; // ip.vPos - 0
    camToPoint = normalize(camToPoint);
    float3 reflectVector = reflect(camToPoint, ip.vNormal);
    reflectVector = rotate3D(reflectVector, float3(0, 0, 1), 18.1f * 3.14f / 180);
    reflectVector = reflectVector * 9.4f;
    float reflectValue = reflectVector.y;
    
    float4 reflectColor = float4(0, 0, 0, 0);
    if (0.2 < reflectValue && reflectValue < 0.5 || 0.6 < reflectValue && reflectValue < 0.7)
    {
        const float brightness = 0.7;
        reflectColor = float4(cb_color.xyz, 1) * brightness;
    }
    
    const float glowBonusLuminocity = 1.4; // todo replace with glow?
    output.finalColor = saturate(colorNew(ip) * glowBonusLuminocity + reflectColor);
    
    return output;
}