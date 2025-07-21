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
    
    
    // add to modelcolor with fake phong lighting
    PointLight light;
    light.position = ip.vPos.xyz + float3(0.f, 0.f, .1f) * uvBump * 0.1;
    light.radius = 0.f;
    light.color = float3(1.f, 1.f, 1.f) * 0.9f;
    light.intensity = 1.f;
    
    // TODO replace with reflection-ish effect
    float3 reflectionColor = 0 * lighting_PBR_pointLight(light, ip.vPos.xyz, ip.vNormal, modelColor, 0.5f, 0.5f) + alpha * alpha * alpha * alpha / 4;
    
    
    // combine refraction and local color
    float lerpValue = dot(normalize(-ip.vPos.xyz), normalMapping(ip.vNormal.xyz, normalize(uvBump)));
    float3 color = lerp(modelColor, lerp(modelColor * refractionColor, refractionColor, 0.2f), lerpValue * lerpValue * 0.95f * (1 -
    alpha * 1));
    color *= exp(-length(ip.vPos.xyz) * cb_vls.absorbptionCoefficient_toEye);
    
    return saturate(float4(color + reflectionColor, 1.f) * 1.2f);
}

float4 MineralTest(v2p ip)
{
    //The refraction we no longer want
    float2 uv = ip.hPos.xy / cb_screenSizes.xy; // Get screen uv
    float3 uvBump = tex_crystalMap.Sample(smp, ip.uv * 2).xyz * 2 - 0.5; // Sample from normal map  
    float3 color = tex_maps[0].Sample(smp, uv).xyz * 5.0f;
    
    
    //float3 modelColor = cb_color.xyz * ip.color.xyz * 1.65f;
    //The color we get in
    float3 modelColorTest = cb_color.xyz;
    
    return float4(modelColorTest, 1.f);
}

DeferredViews main(v2p ip)
{
    DeferredViews output;
        
    //output.finalColor = colorNew(ip);
    //output.finalColor = colorOld(ip); 
    output.finalColor = MineralTest(ip);
    
    return output;
}