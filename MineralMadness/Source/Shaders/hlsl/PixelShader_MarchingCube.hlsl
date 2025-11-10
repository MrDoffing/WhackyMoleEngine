#include "Headers/Terrain.hlsli"
#include "Headers/TerrainMineral.hlsli"
#include "Headers/Math.hlsli"

struct DeferredViews
{
    float4 albedo : SV_TARGET0;
    float4 vnormal : SV_TARGET1;
    float roughness : SV_TARGET2;
    float metallicness : SV_TARGET3;
    float4 emission : SV_TARGET4;
    float4 vposition : SV_TARGET5;
};
struct v2p
{
    float4 hPos : SV_Position;
    float4 vPos : VIEW_POSITION;
    float3 vNormal : NORMAL;
    float3 color : COLOR0;
    float roughness : ROUGHNESS;
    float metallicness : METALLICNESS;
    float4 wPos : WORLD_POSITION;
    float3 wNormal : WORLD_NORMAL;
    float drawMoss : DRAWMOSS;
    float voxelComponents[NR_VOXEL_COMPONENTS] : VOXELCOMPONENT; // size = nr voxel component
    float4 displacement : DISPLACEMENT;
    int layer : LAYER;
    int nrLayers : NR_LAYERS;

};

cbuffer camProps : register(b1)
{
    CameraProperties cb_camProps;
};

cbuffer terrainColor : register(b2)
{
    TerrainInfo cb_terrain;
}

cbuffer TerrainMineralProperties : register(b5) // m_cbuffer_terrainMineralProperties in Graphics.cpp
{
    TerrainMineralProperties cb_terrainMineralProperties;
}

cbuffer globalBuffer : register(b13)
{
    GlobalBuffer cb_global;
}
SamplerState smp : register(s0);
Texture2D tex_crystalMap : register(t0); // crystal normal map


struct ColorCalcOutput
{
    float3 albedo;
    float roughness;
    
    ColorCalcOutput mul(float x)
    {
        ColorCalcOutput o;
        o.albedo = albedo * x;
        o.roughness = roughness * x;
        return o;
    }
    
    ColorCalcOutput add(ColorCalcOutput x)
    {
        ColorCalcOutput o;
        o.albedo = albedo + x.albedo;
        o.roughness = roughness + x.roughness;
        return o;
    }
};


float3 pickColorOption(float3 color, float3 otherColor, int option)
{
    //float angle = cb_global.test.x /*+ cb_global.time / 10*/;
    if (option == 1)
    {
        // complement? prone to alien colors. 
        color = ComplementaryColor(otherColor); // 
    }
    if (option == 2)
    {
        // complement? prone to alien colors. dampen b seems to work. Though now we get black when it wanted just blue
        color = ComplementaryColor(otherColor); // 
        float2 sv = RGBtoHSV(color).gb;
        color.b *= 0.3;
        float3 hsv = RGBtoHSV(color);
        hsv.gb = sv;
        color = HSVtoRGB(hsv);
    }
    if (option == 3)
    {
        // complement? try to move blue to other colors. just ugly. green becomes too saturated. 
        color = ComplementaryColor(otherColor); // 
        color.r += color.b / 2.f;
        color.g += color.b / 2.f;
        color.b *= 0.3;
    }
    if (option == 4)
    {
        // complement? try to move blue to other colors. 
        color = ComplementaryColor(otherColor); // 
        color.r += color.b / 2.f;
        //color.r /= 2.f;
        color.b *= 0.3;
    }
    if (option == 5)
    {
        // very simple. don't think it works well in the blueish area
        color.r = otherColor.r;
    }
    if (option == 6)
    {
        // complement? tried lerping with green. risk of gray :(
        color = lerp(color, ComplementaryColor(otherColor), 0.7);
        //color.b *= 0.3;
    }
    if (option == 7)
    {
        // very simple. works better in the blue area than 5
        color.r = max(otherColor.r, otherColor.b);
    }
    
    if (option == 8)
    {
        // 
        color = ComplementaryColor(otherColor);
        float3 color2 = ComplementaryColor(otherColor, -0.618033988749895);
        if (color.b > color2.b)
            color = color2;
    }
    
    return saturate(color);
}

ColorCalcOutput colorCalcRock(v2p ip)
{
    float3 rockColor = float3(ip.color); // Base color for the rocks
    float3 mossColor = float3(0.5f, 0.6f, 0.05f); // default color for the moss         
    // color experiments
    mossColor = pickColorOption(mossColor, rockColor, (int) cb_terrain.coloringSetting); // comment out or set option 0 to disable
    mossColor *= clamp(ip.displacement.w, 0.5, 1); // make darker when trampled
    float3 mossColor2 = ComplementaryColor(saturate(mossColor * 1.5), -0.1); // set to a close color
    
    float noiseScale = 3.f; // Scale of the noise
    float mossScale = 1.5f; // Scale of the moss patches
    float rockScale = 1.5f; // Scale of the rock pattern
    
    float mossThreshold = 0.5f; // Threshold to determine moss coverage
    float heightValue = ip.wPos.y / cb_terrain.mapHeight;
    mossThreshold = lerp(.5f, .4f, heightValue);
    float angleValue = dot(float3(0, 1, 0), ip.wNormal);
    angleValue = angleValue * 0.5f + 0.5f; // map from [-1,1] to [0,1]
    mossThreshold = lerp(0.7f, mossThreshold, angleValue);
    //mossScale = lerp(5.f, 1.5f, heightValue);

    float layerDistance = 0.06f / (float) ip.nrLayers;
    float3 fragPos = ip.wPos.xyz;
    if (ip.layer > 0)
    {
        const float mossStraightness = true ? 0.75 : cb_global.test.x; //[0, 1]    0: first moss version, 1: straight cylinders, 0.9-ish more like Genshin
        fragPos -= ip.wNormal * layerDistance * mossStraightness * ip.layer; // bring to original. idea more oval shape
    }
    fragPos -= ip.displacement.xyz; // so that the "same" moss is moved.
    float3 scaledPos = fragPos * noiseScale;

    const float layerInfluence = ip.layer / cb_terrain.maxLayers;
    float mossTexture = fbm(scaledPos * mossScale);
    
    float thresholdLeft = 1 - mossThreshold;
    float mossFactor = step(mossThreshold, mossTexture * ip.drawMoss);
    if (ip.layer > 0)
    {
        clip(mossFactor - 0.5f); // clip removes if negative
        
        // if large patch of moss, generate noisier fuzz
        const float fuzzScale = 26;
        float fuzz = smoothNoise(scaledPos * mossScale * fuzzScale);
        const float layerDropoff = 0.25f;
        clip(fuzz - (0.5 + layerInfluence * layerDropoff));

            // slightly larger patches of color
        fuzz = smoothNoise(scaledPos * mossScale * 3);
        fuzz = stepify(fuzz, 8);
        fuzz = lerp(fuzz, 1, 0.2);
        mossTexture = lerp(mossTexture, map(stepify(fuzz, 8), 0, 1, 0.3, 1), 0.9); // less dark spots. looked worse with brighter/different tip color
        mossColor = colorLerp(mossColor, mossColor2, ip.layer / (float) ip.nrLayers);
    }
    mossTexture = lerp(mossTexture, 1, 0.1); // brighten.        
    //mossTexture = stepify(mossTexture, 6);
    
    // calc rock (maybe move to function     
    const float degree = 33.; // default values for preview
    const int level = 4;
    float rockTexture = cellTiling3D(scaledPos * rockScale * float3(0.3f, 1.f, 0.3f), degree, level);
    const int modulu = 5;
    rockTexture %= modulu;
    rockTexture = map(rockTexture, 0, modulu - 1, 0.6f, 1.f);
    rockTexture = lerp(rockTexture, 1.f, 0.3f); // make brighter
    
    float3 finalColor = lerp(rockColor * rockTexture, mossColor * mossTexture, mossFactor);
    
    ColorCalcOutput op;
    op.albedo = finalColor;
    op.roughness = lerp(ip.roughness, 0.95, mossFactor);
    return op;
}

ColorCalcOutput colorCalcFoam(v2p ip)
{
    float noiseScale = 5.f;
    float3 baseColor = float3(0.8f, 0.8f, 0.f);
    float3 foamColor = float3(0.9f, 0.2f, 0.f);
    
    float3 scaledPos = (ip.wPos * noiseScale).xyz;
    scaledPos.y += cb_global.time * 0.2f;
    float foamTexture = fbm(scaledPos);
    
    int steps = 4;
    foamTexture = stepify(foamTexture, 4);
    
    float3 finalColor = lerp(baseColor, foamColor, foamTexture);
    
    ColorCalcOutput op;
    op.albedo = finalColor;
    op.roughness = 0.9f;
    return op;
}



float4 MineralTest(v2p ip)
{
    float t = cb_global.time % 1.f;
    float s = sin(cb_global.time * 2);
    float ss = 1.f + sin(cb_global.time * 2) * 0.1 * 0;
    float ssCracks = 1.f + sin(cb_global.time * 0.5) * 0.001 * 0;

    float4 cb_topColor = float4(cb_terrainMineralProperties.color, 1.f); // todo this color changes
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
    float3 mineralColor = float3(0.0f, 1.0f, 1.0f);
    //return float4(mineralColor, 1.0f);

    //Step 1: Voroni texture for color variation and shatter effect
    const float shatterSize = 18.0f;
    float3 voronoi = voronoiNoise(ip.wPos.xyz * shatterSize);
    float3 colorVariation = lerp(cb_bottomColor.xyz, cb_topColor.xyz, voronoi.y);
    mineralColor = colorVariation;
    return float4(color.xyz, 1.0f);
    return float4(mineralColor, 1.0f);
    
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

ColorCalcOutput colorCalcMineral(v2p ip)
{
    float noiseScale = 5.f;
    float4 baseColor = MineralTest(ip);
    

    
    ColorCalcOutput op;
    op.albedo = baseColor.xyz;
    op.roughness = 0.9f;
    return op;
}

//enum
//class VoxelSubType : UINT8
//{
//	Bedrock = 0,    // indestructable
//	Dirt    = 1,
//	Mineral = 2,    // mineral handeled in other shader
//	Foam    = 3,
//	LENGTH
//};
/*
#define VOXEL_COMPONENT_BEDROCK 0
#define VOXEL_COMPONENT_DIRT 1
#define VOXEL_COMPONENT_MINERAL 2
#define VOXEL_COMPONENT_FOAM 3
#define NR_VOXEL_COMPONENTS 4
*/

struct Component
{
    float partRock;
    float partFoam;
    float partMineral;
};
DeferredViews main(v2p ip)
{
    DeferredViews views;
    views.albedo = float4(ip.color, 1);
    views.vnormal = float4(ip.vNormal, 1);
    views.roughness = ip.roughness;
    views.metallicness = ip.metallicness;
    views.emission = float4(0, 0, 0, 1.f);
    views.vposition = ip.vPos;
    
    if (cb_terrain.detailSetting == 0.f)
    {
        return views;
    }
        
    ColorCalcOutput material = (ColorCalcOutput) 0;

    Component components;
    components.partRock = ip.voxelComponents[VOXEL_COMPONENT_BEDROCK] + ip.voxelComponents[VOXEL_COMPONENT_DIRT];
    components.partFoam = ip.voxelComponents[VOXEL_COMPONENT_FOAM];
    components.partMineral = ip.voxelComponents[VOXEL_COMPONENT_MINERAL];
    
    const float comp[2] =
    {
        ip.voxelComponents[VOXEL_COMPONENT_BEDROCK] + ip.voxelComponents[VOXEL_COMPONENT_DIRT],
                            ip.voxelComponents[VOXEL_COMPONENT_FOAM]
    };
    ip.drawMoss *= comp[0]; // scale with suitable components. This also makes sure no extra layers are present in other materials. IF we want extra layers in another material this might need change...
    if (components.partMineral > components.partRock) // mineral has priority
    {
        material = material.add(colorCalcMineral(ip).mul(1));
        //views.emission = float4(material.albedo,0);
        //material.albedo = float3(0, 0, 0);
    }
    else
    {
        if (components.partRock)
            material = material.add(colorCalcRock(ip).mul(components.partRock)); // Extra layer clipping is done here. Keep this first to save some work.
        else
            clip(-ip.layer);
    
        if (components.partFoam)
            material = material.add(colorCalcFoam(ip).mul(components.partFoam));
    }
    
    
    views.albedo = float4(material.albedo, 1.f);
    views.roughness = material.roughness;
    return views;
}