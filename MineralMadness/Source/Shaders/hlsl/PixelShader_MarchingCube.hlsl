#include "Headers/Terrain.hlsli"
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

cbuffer terrainColor : register(b2)
{
    TerrainInfo cb_terrain;
}

cbuffer globalBuffer : register(b13)
{
    GlobalBuffer cb_global;
}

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

//enum
//class VoxelSubType : UINT8
//{
//	Bedrock = 0,    // indestructable
//	Dirt    = 1,
//	Mineral = 2,    // mineral handeled in other shader
//	Foam    = 3,
//	LENGTH
//};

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
    const float comp[2] =
    {
        ip.voxelComponents[0] + ip.voxelComponents[1],
                            ip.voxelComponents[3]
    };
    ip.drawMoss *= comp[0]; // scale with suitable components. This also makes sure no extra layers are present in other materials. IF we want extra layers in another material this might need change...
    if (comp[0])
        material = material.add(colorCalcRock(ip).mul(comp[0])); // Extra layer clipping is done here. Keep this first to save some work.
    else
        clip(-ip.layer);
    
    if (comp[1])
        material = material.add(colorCalcFoam(ip).mul(comp[1]));
    views.albedo = float4(material.albedo, 1.f);
    views.roughness = material.roughness;
    return views;
}