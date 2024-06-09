#define NR_DIGGHOLES = 20;
#define NR_VOXEL_COMPONENTS 4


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
    float terrainComponents[NR_VOXEL_COMPONENTS] : VOXELCOMPONENT; // size = nr voxel component
};

cbuffer terrainColor : register(b2)
{
    float4 cb_colorFloor[4];
    float4 cb_colorWall[4];
    float4 cb_colorCeil[4];
    float2 cb_colorLimits;
    float cb_terrainHightInv;
    float cb_padding;
    
    float4 cb_diggHoles[20];
}

cbuffer GlobalBuffer : register(b13)
{
    float cb_time;
    float cb_mapHeight;
    float2 padding;
    
    float4 cb_test;     // good to use with prototyping through ImGui tab
}

float noise(float3 p)
{
    return frac(sin(dot(p, float3(12.9898, 78.233, 45.164))) * 43758.5453);
}

float smoothNoise(float3 p)
{
    float3 i = floor(p);
    float3 f = frac(p);

    float n000 = noise(i);
    float n100 = noise(i + float3(1.0, 0.0, 0.0));
    float n010 = noise(i + float3(0.0, 1.0, 0.0));
    float n110 = noise(i + float3(1.0, 1.0, 0.0));
    float n001 = noise(i + float3(0.0, 0.0, 1.0));
    float n101 = noise(i + float3(1.0, 0.0, 1.0));
    float n011 = noise(i + float3(0.0, 1.0, 1.0));
    float n111 = noise(i + float3(1.0, 1.0, 1.0));

    float3 u = f * f * (3.0 - 2.0 * f);

    return lerp(lerp(lerp(n000, n100, u.x), lerp(n010, n110, u.x), u.y),
                lerp(lerp(n001, n101, u.x), lerp(n011, n111, u.x), u.y), u.z);
}

float fbm(float3 p)
{
    float value = 0.0;
    float amplitude = 0.5;
    float3 shift = float3(100.0, 100.0, 100.0);
    for (int i = 0; i < 5; ++i)
    {
        value += amplitude * smoothNoise(p);
        p = p * 2.0 + shift;
        amplitude *= 0.5;
    }
    return value;
}

//cbuffer Constants : register(b0)
//{
//    float3 rockColor; // Base color for the rocks
//    float3 mossColor; // Color for the moss
//    float mossThreshold; // Threshold to determine moss coverage
//    float noiseScale; // Scale of the noise
//    float mossScale; // Scale of the moss patches
//};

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

float stepify(float value, int steps)
{
    value = steps * value;
    value = round(value);
    value /= steps;
    return value;
}

ColorCalcOutput colorCalcRock(v2p ip)
{
    float3 rockColor = float3(ip.color); // Base color for the rocks
    float3 mossColor = float3(0.1f, 0.6f, 0.05f); // Color for the moss
    float noiseScale = 3.f; // Scale of the noise
    float mossScale = 2.f; // Scale of the moss patches
    float rockScale = 1.5f; // Scale of the rock pattern
    
    float mossThreshold = 0.5f; // Threshold to determine moss coverage
    float heightValue = ip.wPos.y / cb_mapHeight;
    mossThreshold = lerp(.6f, .4f, heightValue);
    float angleValue = dot(float3(0, 1, 0), ip.wNormal);
    angleValue = angleValue * 0.5f + 0.5f; // map from [-1,1] to [0,1]
    mossThreshold = lerp(0.7f, mossThreshold, angleValue);
    //mossScale = lerp(5.f, 1.5f, heightValue);
    
    float3 fragPos = ip.wPos.xyz;
    float3 scaledPos = fragPos * noiseScale;
    float rockTexture = fbm(scaledPos * rockScale);
    float mossTexture = fbm(scaledPos * mossScale);
        
    mossTexture = stepify(mossTexture, 10);
    rockTexture = stepify(rockTexture, 4);
    
    rockTexture = lerp(rockTexture, 1.f, 0.3f); // make brighter
    
    //float mossFactor = mossTexture;
    float mossFactor = step(mossThreshold, mossTexture);
    mossFactor *= ip.drawMoss;
    mossFactor = stepify(mossFactor, 4);
    
    float3 finalColor = lerp(rockColor * rockTexture, mossColor * mossTexture, mossFactor);
    
    ColorCalcOutput op;
    op.albedo = float4(finalColor, 1.f);
    op.roughness = lerp(ip.roughness, 0.95, mossFactor);
    return op;
}

ColorCalcOutput colorCalcFoam(v2p ip)
{
    float noiseScale = 5.f;
    float3 baseColor = float3(0.8f, 0.8f, 0.f);
    float3 foamColor = float3(0.9f, 0.2f, 0.f);
    
    float3 scaledPos = ip.wPos * noiseScale;
    scaledPos.y += cb_time * 0.2f;
    float foamTexture = fbm(scaledPos);
    
    int steps = 4;
    foamTexture = stepify(foamTexture, 4);
    
    float3 finalColor = lerp(baseColor, foamColor, foamTexture);
    
    ColorCalcOutput op;
    op.albedo = finalColor;
    op.roughness = 0.9f;
    return op;
}

float map(float value, float min1, float max1, float min2, float max2)
{
    return min2 + (value - min1) * (max2 - min2) / (max1 - min1);
}

//enum
//class VoxelSubType : UINT8
//{
//	Bedrock, // indestructable
//	Dirt,
//	Mineral,    // mineral handeled in other shader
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
    
    if (cb_test.w == 0.f)
    {
        return views;
    }
    
    ColorCalcOutput material = (ColorCalcOutput) 0;
    
    material = material.add(colorCalcFoam(ip).mul(ip.terrainComponents[3]));
    material = material.add(colorCalcRock(ip).mul(ip.terrainComponents[0] + ip.terrainComponents[1]));
    
    views.albedo = float4(material.albedo, 1.f);
    views.roughness = material.roughness;
    return views;
}