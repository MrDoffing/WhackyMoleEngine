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
    float4 color : DIFFUSE;
    float roughness : ROUGHNESS;
    float metallicness : METALLICNESS;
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
    int cb_vls_pointlight_samples;
    int cb_vls_spotlight_samples;
    float cb_vls_pointlight_fogIntensity;
    float cb_vls_spotlight_fogIntensity;
    float cb_vls_absorbptionCoefficient_toEye;
    float cb_vls_pointlight_absorbptionCoefficient;
    float cb_vls_spotlight_absorbptionCoefficient;
    float cb_vls_scatteringDeltaDistance;
    float4 cb_vls_fogColor;
};
cbuffer ProjectionProperties : register(b4)
{
    float cb_fieldOfView;
    float cb_aspectRatio;
    float cb_nearPlane;
    float cb_farPlane;
};

Texture2D tex_maps[2] : register(t0); // 0: summarise color, 1: small depth
Texture2D tex_crystalMap : register(t4); // crystal normal map
SamplerState smp : register(s0);

float linearizeDepth(float depth)
{
    float n = cb_nearPlane; // camera z near
    float f = cb_farPlane; // camera z far    
    return (f * n) / (f + depth * (n - f));
}

float3 normalMapping(float3 normal, float3 mappedNormal)
{
    // create change of basis matrix to transform the normal
    float3 tangent = normalize(mappedNormal - normal * dot(mappedNormal, normal));
    float3 bitangent = cross(normal, tangent);
    float3x3 tbn = float3x3(tangent, bitangent, normal);
    return mul(mappedNormal, tbn);
}

DeferredViews main(v2p ip)
{
    DeferredViews output;
    
    float2 uv = ip.hPos.xy / cb_screenSizes.xy; // Get screen uv
    float3 uvBump = tex_crystalMap.Sample(smp, ip.uv * 2).xyz * 2 - 0.5; // Sample from normal map
    uvBump = normalize(uvBump) * cb_refracSetting.x;
    if (ip.vPos.z < linearizeDepth(tex_maps[1].Sample(smp, uv + uvBump.xy).x))  // if sample offset is behind origin, it's safe to use
        uv += uvBump.xy;
    
    float3 color = tex_maps[0].Sample(smp, uv).xyz * 2;
    float3 modelColor = cb_color.xyz * ip.color.xyz * 1.65f;
    float lerpValue = dot(normalize(-ip.vPos.xyz), normalMapping(ip.vNormal.xyz, normalize(uvBump)));
    color = lerp(modelColor, lerp(modelColor * color, color, 0.2f), lerpValue * lerpValue * 0.75f);
    color *= exp(-length(ip.vPos.xyz) * cb_vls_absorbptionCoefficient_toEye);
    
    output.finalColor = float4(color, 1.f);
    output.albedo = float4(modelColor, 1.f);
    output.vnormal = float4(ip.vNormal, 1.f);
    output.roughness = 0.0f;
    output.metallicness = 0.0f;
    output.emission = float4(0, 0, 0, 0);
    output.vposition = ip.vPos;
    
    return output;
}