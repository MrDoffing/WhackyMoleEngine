#include "Headers/Math.hlsli"
#include "Headers/TerrainMineral.hlsli"

struct v2p
{
    float4 hPos : SV_Position;
    float4 vPos : VIEW_POSITION;
    float4 wPos : WORLD_POSITION;
    float3 vNormal : NORMAL;
    float3 wNormal : WORLD_NORMAL;
};

cbuffer TerrainMineralProperties : register(b5) // m_cbuffer_terrainMineralProperties in Graphics.cpp
{
    TerrainMineralProperties cb_terrainMineralProperties;
}

cbuffer globalBuffer : register(b13)
{
    GlobalBuffer cb_global;
}
cbuffer camProps : register(b1)
{
    CameraProperties cb_camProps;
};
Texture2D tex_crystalMap : register(t0); // crystal normal map
SamplerState smp : register(s0);

struct DeferredViews
{
    float4 albedo : SV_TARGET0;
    float4 vnormal : SV_TARGET1;
    float roughness : SV_TARGET2;
    float metallicness : SV_TARGET3;
    float4 emission : SV_TARGET4;
    float4 vposition : SV_TARGET5;
};

//float s(float speed, float amp)
//{
//    return sin(cb_global.time * speed) * amp;
//}

// from https://godotshaders.com/shader/parallax-ice-for-fake-depth-to-plane-meshes/
float blendOverlay_f(float base, float blend)
{
    float branchless = step(base, 0.5);
    return (2.0 * base * blend) * branchless + (1.0 - 2.0 * (1.0 - base) * (1.0 - blend)) * (1.0 - branchless); //This is branchless version
}

float3 blendOverlay(float3 base, float3 blend)
{
    return float3(blendOverlay_f(base.r, blend.r), blendOverlay_f(base.g, blend.g), blendOverlay_f(base.b, blend.b));
}
cbuffer ProjectionProperties : register(b4)
{
    FrustumProperties cb_frustum;
};

float4 MineralTest(v2p ip)
{
    float t = cb_global.time % 1.f;
    float s = sin(cb_global.time * 2);
    float ss = 1.f + sin(cb_global.time * 2) * 0.1;
    float ssCracks = 1.f + sin(cb_global.time * 0.5) * 0.001 * 0;

    float4 cb_topColor = float4(cb_terrainMineralProperties.color, 1.f);
    float4 cb_bottomColor = float4(cb_terrainMineralProperties.color, 1.f) * 0.;
    float4 cb_shineColor = float4(cb_terrainMineralProperties.color, 1.f);
    float3 fragWorldPos = ip.wPos.xyz + ss * 0.02;
    float3 fragWorldNormal = ip.wNormal;
    float4 cb_refracSetting = float4(cb_terrainMineralProperties.color, 1.f); // uv multiplier, sampleColorMultiplier, 

    
    float2 uvXAxis = float2(fragWorldPos.z % 1.f, fragWorldPos.y % 1.f);
    float2 uvYAxis = float2(fragWorldPos.x % 1.f, fragWorldPos.z % 1.f);
    float2 uvZAxis = float2(fragWorldPos.x % 1.f, fragWorldPos.y % 1.f);
    float3 uvBumpXAxis = tex_crystalMap.Sample(smp, uvXAxis).xyz * 2.f - 1.0f; // Sample from normal map
    float3 uvBumpYAxis = tex_crystalMap.Sample(smp, uvYAxis).xyz * 2.f - 1.0f; // Sample from normal map
    float3 uvBumpZAxis = tex_crystalMap.Sample(smp, uvZAxis).xyz * 2.f - 1.0f; // Sample from normal map
    float dotXAxis = abs(dot(fragWorldNormal, float3(1, 0, 0)));
    float dotYAxis = abs(dot(fragWorldNormal, float3(0, 1, 0)));
    float dotZAxis = abs(dot(fragWorldNormal, float3(0, 0, 1)));
    float3 blendedBump = normalize(uvBumpXAxis * dotXAxis + uvBumpYAxis * dotYAxis + uvBumpZAxis * dotZAxis);

    DeferredViews views;
    float3 color = cb_terrainMineralProperties.color;
    ip.vNormal = float4(normalMapping(ip.vNormal, blendedBump), 1.f);
    
    
    
    
    //Our starting color, will be written over
    float3 mineralColor = float3(1.0f, 0.0f, 0.0f);
    //return float4(mineralColor, 1.0f);

    //Step 1: Voroni texture for color variation and shatter effect
    const float shatterSize = 18.0f;
    float3 voronoi = voronoiNoise(ip.wPos.xyz * shatterSize);
    float3 colorVariation = lerp(cb_bottomColor.xyz, cb_topColor.xyz, voronoi.y);
    mineralColor = colorVariation;
    //return float4(mineralColor, 1.0f);
    
    //Step 2: create reflextion based on camera angle
    float3 shineValue = dot(ip.vNormal, cb_camProps.forward.xyz);
    float3 shineColor = lerp(cb_topColor.xyz, cb_bottomColor.xyz, shineValue);
    mineralColor = BlendModeSoftLight(shineColor, mineralColor);
    //return float4(mineralColor, 1.0f);
    
    //Step 8: Our old refraction code
    //float2 cb_screenSizes = float2(2000,1080);
    //float2 uv = ip.hPos.xy / cb_screenSizes.xy; // Get screen uv
    //float3 uvBump = tex_crystalMap.Sample(smp, uvXAxis.xy * 0.5f).xyz * 2 - 0.5; // Sample from normal map
    //uvBump = normalize(uvBump) * cb_refracSetting.x;
    //if (ip.vPos.z < linearizeDepth(tex_crystalMap.Sample(smp, uv + uvBump.xy).x, cb_frustum))
    //{ // if sample offset is behind origin, it's safe to use
    //    uv += uvBump.xy;
    //}
    //float3 refractionColor = tex_crystalMap.Sample(smp, uv).xyz * 2;
    //float3 modelColor = cb_topColor.xyz * cb_topColor.xyz;
    //float lerpValue = dot(normalize(-ip.vPos.xyz), normalMapping(ip.vNormal.xyz, normalize(uvBump)));
    //refractionColor = lerp(modelColor, lerp(modelColor * refractionColor, refractionColor, 0.05f), lerpValue * lerpValue * 0.95f);
    //mineralColor = BlendModeMultiply(mineralColor, refractionColor);
    //return float4(mineralColor, 1.0f);
    
    
    //Step 3: Set gradient based on mineral hight 
    const float generalMineralHeight = 0.25f; //actual hight is 0.15, but it looks better it if's taller
    float GradientHightValue = saturate(2 / generalMineralHeight);
    float3 gradientColor = colorLerp(cb_topColor.xyz, cb_bottomColor.xyz, 1 - GradientHightValue);
    mineralColor = colorLerp(mineralColor, gradientColor, 0.4f);
    //return float4(mineralColor, 1.0f);

    //Step 4: Voroni texture cracks based view space
    const float crackSize = 8.0f;
    const float lineThickness = 20.0f /** ss*/; //higher number is thiner
    const float intensity = 0.6f;
    float3 voronoiCamera = voronoiNoise(ip.wPos.xyz * crackSize * ssCracks);
    float cracks = voronoiCamera.x - (voronoiCamera.z * lineThickness);
    cracks = saturate(cracks);
    cracks = cracks * intensity;
    float3 crackColor = BlendModeMultiply(cb_shineColor.xyz, float3(cracks, cracks, cracks));
    mineralColor = BlendModeColorDodge(mineralColor, crackColor);
    //return float4(mineralColor, 1.0f);
    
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
    reflectionColor = BlendModeMultiply(reflectionColor, cb_shineColor.xyz) * 0.0;
    mineralColor = BlendModeColorDodge(mineralColor, reflectionColor * 0.5f);
    
    
    
    float val = 1.f - abs(dot(ip.vNormal, float3(0, 0, 1)));
    float3 fresnelColor = float3(val, val, val);
    mineralColor = BlendModeColorDodge(mineralColor, fresnelColor * 0.5f);
    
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
    return float4(mineralColor, 1.0f) * 0.3;
}

DeferredViews main(v2p ip)
{
    float3 fragWorldPos = ip.wPos.xyz;
    float3 fragWorldNormal = ip.wNormal;
    float t = cb_global.time % 1.f;
    float s = sin(cb_global.time * 2);

    float2 uvXAxis = float2(fragWorldPos.z % 1.f, fragWorldPos.y % 1.f);
    float2 uvYAxis = float2(fragWorldPos.x % 1.f, fragWorldPos.z % 1.f);
    float2 uvZAxis = float2(fragWorldPos.x % 1.f, fragWorldPos.y % 1.f);
    float3 uvBumpXAxis = tex_crystalMap.Sample(smp, uvXAxis).xyz * 2.f - 1.0f; // Sample from normal map
    float3 uvBumpYAxis = tex_crystalMap.Sample(smp, uvYAxis).xyz * 2.f - 1.0f; // Sample from normal map
    float3 uvBumpZAxis = tex_crystalMap.Sample(smp, uvZAxis).xyz * 2.f - 1.0f; // Sample from normal map
    float dotXAxis = abs(dot(fragWorldNormal, float3(1, 0, 0)));
    float dotYAxis = abs(dot(fragWorldNormal, float3(0, 1, 0)));
    float dotZAxis = abs(dot(fragWorldNormal, float3(0, 0, 1)));
    float3 blendedBump = normalize(uvBumpXAxis * dotXAxis + uvBumpYAxis * dotYAxis + uvBumpZAxis * dotZAxis);

    DeferredViews views;
    float3 color = cb_terrainMineralProperties.color;
    views.albedo = float4(color, 1.f);
    views.vnormal = float4(normalMapping(ip.vNormal, blendedBump), 1.f);
    views.roughness = 1.f;
    views.metallicness = 0.f;
	
    
    views.emission = MineralTest(ip);
    views.vposition = ip.vPos;

    return views;
}

void trash2(v2p ip)
{
    float3 fragWorldPos = ip.wPos.xyz;
    float3 fragWorldNormal = ip.wNormal;
    float t = cb_global.time % 1.f;
    float s = sin(cb_global.time * 2);

    float2 uvXAxis = float2(fragWorldPos.z % 1.f, fragWorldPos.y % 1.f);
    float2 uvYAxis = float2(fragWorldPos.x % 1.f, fragWorldPos.z % 1.f);
    float2 uvZAxis = float2(fragWorldPos.x % 1.f, fragWorldPos.y % 1.f);
    float3 uvBumpXAxis = tex_crystalMap.Sample(smp, uvXAxis).xyz * 2.f - 1.0f; // Sample from normal map
    float3 uvBumpYAxis = tex_crystalMap.Sample(smp, uvYAxis).xyz * 2.f - 1.0f; // Sample from normal map
    float3 uvBumpZAxis = tex_crystalMap.Sample(smp, uvZAxis).xyz * 2.f - 1.0f; // Sample from normal map
    float dotXAxis = abs(dot(fragWorldNormal, float3(1, 0, 0)));
    float dotYAxis = abs(dot(fragWorldNormal, float3(0, 1, 0)));
    float dotZAxis = abs(dot(fragWorldNormal, float3(0, 0, 1)));
    float3 blendedBump = normalize(uvBumpXAxis * dotXAxis + uvBumpYAxis * dotYAxis + uvBumpZAxis * dotZAxis);

    DeferredViews views;
    float3 color = cb_terrainMineralProperties.color;
    views.albedo = float4(color, 1.f);
    views.vnormal = float4(normalMapping(ip.vNormal, blendedBump), 1.f);
    views.roughness = 1.f;
    views.metallicness = 0.f;
	
    float4 layer0 = /*views.albedo **/float4(blendedBump, 0) * 0.01;
    
    //layer0 = layer0 * layer0;
    //layer0 = layer0 * layer0;
    //layer0 = layer0 * layer0;
    layer0 = saturate(layer0);
    //layer0 = layer0 * layer0;
    //layer0 = layer0 * layer0;
    //layer0 = layer0 * layer0;
	
    /*
    todo do something with -normal 
    maybe stepify
    actually use normal map to create layers
    */
    float2 uvXAxis2 = float2(fragWorldPos.z % 1.f, fragWorldPos.y % 1.f);
    float2 uvYAxis2 = float2(fragWorldPos.x % 1.f, fragWorldPos.z % 1.f);
    float2 uvZAxis2 = float2(fragWorldPos.x % 1.f, fragWorldPos.y % 1.f);
    float3 uvBumpXAxis2 = tex_crystalMap.Sample(smp, uvXAxis2).xyz * 2.f - 1.0f; // Sample from normal map
    float3 uvBumpYAxis2 = tex_crystalMap.Sample(smp, uvYAxis2).xyz * 2.f - 1.0f; // Sample from normal map
    float3 uvBumpZAxis2 = tex_crystalMap.Sample(smp, uvZAxis2).xyz * 2.f - 1.0f; // Sample from normal map
    float3 blendedBump2 = normalize(uvBumpXAxis2 * dotXAxis + uvBumpYAxis2 * dotYAxis * (1. + s * 0.9) + uvBumpZAxis2 * dotZAxis);
    float val = uvBumpXAxis2 * dotXAxis + uvBumpYAxis2 * dotYAxis * (1. + s * 0.9) + uvBumpZAxis2 * dotZAxis;
    val = stepify(val, 3) * 0.8;
    
    
    
    if (val < 0.25)
        val = 0;
    blendedBump2 = normalize(blendedBump2);
    ip.vNormal = normalize(ip.vNormal);
    val = dot(blendedBump2, float3(1, 1, 0)) * 2;
    val = 1.f - abs(dot(float4(normalMapping(ip.vNormal, blendedBump2), 1.f), float3(0, 0, 1)));
    //views.vnormal = float4(normalMapping(ip.vNormal, blendedBump), 1.f);

    
    
    //val = stepify(val, 12) * 0.8;
    if (val < 0.7)
        val = 0.0;
    val = val * 0.1;
        
    
    float3 layer1 = color * val;
    layer1 = saturate(layer1);
    
    views.emission = float4((layer0.xyz + layer1.xyz), 0.f);
    views.vposition = ip.vPos;

}

void trash(v2p ip)
{
    float3 fragWorldPos = ip.wPos.xyz;
    float3 fragWorldNormal = ip.wNormal;
    float t = cb_global.time % 1.f;
    float s = sin(cb_global.time * 2);

    float2 uvXAxis = float2(fragWorldPos.z % 1.f, fragWorldPos.y % 1.f);
    float2 uvYAxis = float2(fragWorldPos.x % 1.f, fragWorldPos.z % 1.f);
    float2 uvZAxis = float2(fragWorldPos.x % 1.f, fragWorldPos.y % 1.f);
    float3 uvBumpXAxis = tex_crystalMap.Sample(smp, uvXAxis).xyz * 2.f - 1.0f; // Sample from normal map
    float3 uvBumpYAxis = tex_crystalMap.Sample(smp, uvYAxis).xyz * 2.f - 1.0f; // Sample from normal map
    float3 uvBumpZAxis = tex_crystalMap.Sample(smp, uvZAxis).xyz * 2.f - 1.0f; // Sample from normal map
    float dotXAxis = abs(dot(fragWorldNormal, float3(1, 0, 0)));
    float dotYAxis = abs(dot(fragWorldNormal, float3(0, 1, 0)));
    float dotZAxis = abs(dot(fragWorldNormal, float3(0, 0, 1)));
    float3 blendedBump = normalize(uvBumpXAxis * dotXAxis + uvBumpYAxis * dotYAxis + uvBumpZAxis * dotZAxis);

    DeferredViews views;
    float3 color = cb_terrainMineralProperties.color;
    views.albedo = float4(color, 1.f);
    views.vnormal = float4(normalMapping(ip.vNormal, blendedBump), 1.f);
    views.roughness = 1.f;
    views.metallicness = 0.f;
	
    float4 layer0 = /*views.albedo **/float4(blendedBump, 0) * .2;
    
    //layer0 = layer0 * layer0;
    //layer0 = layer0 * layer0;
    //layer0 = layer0 * layer0;
    layer0 = saturate(layer0);
    //layer0 = layer0 * layer0;
    //layer0 = layer0 * layer0;
    //layer0 = layer0 * layer0;
	
    /*
    todo do something with -normal 
    maybe stepify
    actually use normal map to create layers
    */
    float2 uvXAxis2 = (uvXAxis + float2(normalize(ip.vPos.xy) * 0.1)) % 1.f;
    float2 uvYAxis2 = (uvYAxis + float2(normalize(ip.vPos.xy) * 0.1)) % 1.f;
    float2 uvZAxis2 = (uvZAxis + float2(normalize(ip.vPos.xy) * 0.1)) % 1.f;
    float3 uvBumpXAxis2 = tex_crystalMap.Sample(smp, uvXAxis2).xyz * 2.f - 1.0f; // Sample from normal map
    float3 uvBumpYAxis2 = tex_crystalMap.Sample(smp, uvYAxis2).xyz * 2.f - 1.0f; // Sample from normal map
    float3 uvBumpZAxis2 = tex_crystalMap.Sample(smp, uvZAxis2).xyz * 2.f - 1.0f; // Sample from normal map
    //float3 blendedBump2 = normalize(uvBumpXAxis2 * dotXAxis + uvBumpYAxis2 * dotYAxis * (1. + s * 0.9) + uvBumpZAxis2 * dotZAxis);
    float3 blendedBump2 = normalize(uvBumpXAxis2 * dotXAxis + uvBumpYAxis2 * dotYAxis * (1. + s * 0.9) + uvBumpZAxis2 * dotZAxis);
    float4 layer1 = /*views.albedo **/float4(blendedBump2, 0) * 0.1;
    stepify(layer1, 4);
    views.emission = float4((layer0.xyz + layer1.xyz), 0.f);
    views.vposition = ip.vPos;
}