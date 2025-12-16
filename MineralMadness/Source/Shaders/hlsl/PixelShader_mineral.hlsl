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
    float4 wPos : WORLD_POSITION;
    float3 oPos : OBJECT_POSITION;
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
cbuffer camProps : register(b1)
{
    CameraProperties cb_camProps;
};
cbuffer objectBuffer : register(b2)
{
    float4 cb_topColor;
    float4 cb_bottomColor;
    float4 cb_shineColor;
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
    float3 modelColor = cb_topColor.xyz * ip.color.xyz * 1.65f;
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
    float3 compColor = ComplementaryColor(cb_topColor.xyz);
    
    float3 modelColor = ip.color.xyz * 1.f;
    modelColor *= lerp(cb_topColor.xyz, compColor, 1 - modeColorInterpolationValue);
    
    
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
    //Our starting color, will be written over
    float3 mineralColor = float3(1.0f, 0.0f, 0.0f);

    //Step 1: Voroni texture for color variation and shatter effect
    const float shatterSize = 18.0f;
    float3 voronoi = voronoiNoise(ip.wPos.xyz * shatterSize);
    float3 colorVariation = lerp(cb_bottomColor.xyz, cb_topColor.xyz, voronoi.y);
    mineralColor = colorVariation;
    
    //Step 2: create reflextion based on camera angle
    float3 shineValue = dot(ip.vNormal, cb_camProps.forward.xyz);
    float3 shineColor = lerp(cb_topColor.xyz, cb_bottomColor.xyz, shineValue);
    mineralColor = BlendModeSoftLight(shineColor, mineralColor);
    
    //Step 8: Our old refraction code
    float2 uv = ip.hPos.xy / cb_screenSizes.xy; // Get screen uv
    float3 uvBump = tex_crystalMap.Sample(smp, ip.uv * 0.5f).xyz * 2 - 0.5; // Sample from normal map
    uvBump = normalize(uvBump) * cb_refracSetting.x;
    if (ip.vPos.z < linearizeDepth(tex_maps[1].Sample(smp, uv + uvBump.xy).x, cb_frustum))
    { // if sample offset is behind origin, it's safe to use
        uv += uvBump.xy;
    }
    float3 refractionColor = tex_maps[0].Sample(smp, uv).xyz * 2;
    float3 modelColor = cb_topColor.xyz * ip.color.xyz;
    float lerpValue = dot(normalize(-ip.vPos.xyz), normalMapping(ip.vNormal.xyz, normalize(uvBump)));
    refractionColor = lerp(modelColor, lerp(modelColor * refractionColor, refractionColor, 0.05f), lerpValue * lerpValue * 0.95f);
    mineralColor = BlendModeMultiply(mineralColor, refractionColor);
    
    //Step 3: Set gradient based on mineral hight 
    const float generalMineralHeight = 0.25f; //actual hight is 0.15, but it looks better it if's taller
    float GradientHightValue = saturate(ip.localHeight / generalMineralHeight);
    float3 gradientColor = colorLerp(cb_topColor.xyz, cb_bottomColor.xyz, 1 - GradientHightValue);
    mineralColor = colorLerp(mineralColor, gradientColor, 0.4f);

    //Step 4: Voroni texture cracks based view space
    const float crackSize = 8.0f;
    const float lineThickness = 70.0f; //higher number is thiner
    const float intensity = 0.6f;
    float3 voronoiCamera = voronoiNoise(ip.wPos.xyz * crackSize);
    float cracks = voronoiCamera.x - (voronoiCamera.z * lineThickness);
    cracks = saturate(cracks);
    cracks = cracks * intensity;
    float3 crackColor = BlendModeMultiply(cb_shineColor.xyz, float3(cracks, cracks, cracks));
    mineralColor = BlendModeColorDodge(mineralColor, crackColor);
    
    //Step 7: Reflections
    //black, white, black, white, black
    static const float3 reflectColors[5] =
    {
        float3(0.0f, 0.0f, 0.0f),
        float3(1.0f, 1.0f, 1.0f),
        float3(0.0f, 0.0f, 0.0f),
        float3(1.0f, 1.0f, 1.0f),
        float3(0.0f, 0.0f, 0.0f)
    };
    
    static const float reflectStops[5] =
    {
        0.2f,
        0.5f,
        0.55f,
        0.62f,
        0.78f,
    };
    
    // I have no clue what I did, but somehow this worked, yay?
    float3 viewVec = normalize(cb_camProps.position.xyz - ip.wPos.xyz);
    float3 reflectionArea = saturate(dot(ip.vNormal, viewVec)) * GradientHightValue + (generalMineralHeight - 0.1f);
    float3 reflectionColor = float3(0.0f, 0.0f, 0.0f);
    
    for (int stops = 0; stops < 5; stops++)
    {
        if (reflectStops[stops] <= reflectionArea.z)
        {
            reflectionColor = reflectColors[stops];

        }

    }
    reflectionColor = BlendModeMultiply(reflectionColor, cb_shineColor.xyz);
    mineralColor = BlendModeColorDodge(mineralColor, reflectionColor * 0.5f);
    /*
    QUICK REFRENCE
    
    BlendModeNormal
    BlendModeDarken
    BlendModeMultiply
    BlendModeMix
    BlendModeColorBurn
    BlendModeLinearBurn
    BlendModeLighten
    BlendModeScreen
    BlendModeColorDodge
    BlendModeLinearDodge
    BlendModeOverlay
    BlendModeSoftLight
    BlendModeHardLight
    BlendModeVividLight
    BlendModeLinearLight
    BlendModePinLight
    BlendModeHardMix
    BlendModeDifference
    BlendModeExclusion
    BlendModeSubtract
    BlendModeDivide
    */
    return float4(mineralColor, 1.0f);
}

DeferredViews main(v2p ip)
{
    DeferredViews output = (DeferredViews)0;
        
    //output.finalColor = colorNew(ip);
    //output.finalColor = colorOld(ip); 
    output.finalColor = MineralTest(ip);
    
    return output;
}