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
    // color experiments

    float noiseScale = 3.f; // Scale of the noise
    float mossScale = 1.5f; // Scale of the moss patches
    float rockScale = 1.5f; // Scale of the rock pattern
    
    float3 fragPos = ip.wPos.xyz;
    float3 scaledPos = fragPos * noiseScale;

    // calc rock (maybe move to function     
    const float degree = 33.; // default values for preview
    const int level = 4;
    float rockTexture = cellTiling3D(scaledPos * rockScale * float3(0.3f, 1.f, 0.3f), degree, level);
    const int modulu = 5;
    rockTexture %= modulu;
    rockTexture = map(rockTexture, 0, modulu - 1, 0.6f, 1.f);
    rockTexture = lerp(rockTexture, 1.f, 0.3f); // make brighter
    
    float3 finalColor = rockColor * rockTexture;
    
    ColorCalcOutput op;
    op.albedo = finalColor;
    op.roughness = ip.roughness;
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
//	Bedrock, // indestructable
//	Dirt,
//	Dirt_H1,
//	Dirt_H2,
//	Dirt_H3,
//	Dirt_H4,
//	Mineral, // handled in other shader
//	Foam,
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
    const float componentSum = 1.f; // sum of voxel components should be 1
    const float mineralQuantity = ip.voxelComponents[6];
    const float foamQuantity = ip.voxelComponents[7];
    const float rockQuantity = componentSum - mineralQuantity - foamQuantity; // ignore mineral and foam
    if (rockQuantity)
        material = material.add(colorCalcRock(ip).mul(rockQuantity)); // Extra layer clipping is done here. Keep this first to save some work.
    else if (foamQuantity)
        material = material.add(colorCalcFoam(ip).mul(foamQuantity));
    views.albedo = float4(material.albedo, 1.f);
    views.roughness = material.roughness;
    return views;
}