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
    float layer : LAYER;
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

cbuffer globalBuffer : register(b13)
{
    GlobalBuffer cb_global;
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

float fbm(float3 p, int levels = 5)
{
    float value = 0.0;
    float amplitude = 0.5;
    float3 shift = float3(100.0, 100.0, 100.0);
    for (int i = 0; i < levels; ++i)
    {
        value += amplitude * smoothNoise(p);
        p = p * 2.0 + shift;
        amplitude *= 0.5;
    }
    return value;
}

// creates a sphere grid of the squared distance to the center
float sphereGrid(float3 uv)
{
    float3 squaregrid = frac(uv) - .5; //rectangular grid with center in the middle
    float spheregrid = dot(squaregrid, squaregrid); //squared distance form scenter
    return spheregrid;
}

int hash(float3 x)
{
    return x.x * 17 + x.y * 37 + x.z;
}

// makes a tiling cell pattern. Returns {voronoi value, (pseudo) cell index}
float cellTiling3D(float3 uvw, float degree, int level)
{
    float c = sphereGrid(uvw); // first grid
    
    // choose a deg/scale and calculate it here desmos.com/calculator/refsu6mvlj
    float rad = (PI * degree) / 180.; //degree to radians   
    // This is rotation matrix X * Z, because symtery no 3. rot needed
    float3x3 m = float3x3(cos(rad), -cos(rad) * sin(rad), pow(sin(rad), 2.),
                 sin(rad), pow(cos(rad), 2.), -cos(rad) * sin(rad),
                 0., sin(rad), cos(rad));
    
    //If you want two indepented seperate rotations for X,Z use this
    /*mat3 mZ = mat3(cos(rad), -sin(rad), 0.,
                  sin(rad), cos(rad), 0.,
                  0., 0., 1.); // rotation matric Z Axis
    mat3 mX = mat3(1., 0., 0.,
                   0., cos(rad), -sin(rad),
                   0., sin(rad), cos(rad)); // rotation matric X Axis                                      
    mat3 m = mX * mZ * scale; //scale and rotate. */
    
    // precalculate the m*m for perfromance
    float ret = 0.f;
    for (int i = 0; i < level - 1; i++)
    {
        uvw = mul(uvw, m); //each iteration gets rotated and scaled one addional time
        float cn = sphereGrid(uvw);
        if (cn < c)
        {
            c = cn; // blending the voronoi with 
            ret = hash(floor(uvw) - .5);
        }
    }
    
    return ret;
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
    float mossScale = 1.5f; // Scale of the moss patches
    float rockScale = 1.5f; // Scale of the rock pattern
    
    float mossThreshold = 0.5f; // Threshold to determine moss coverage
    float heightValue = ip.wPos.y / cb_global.mapHeight;
    mossThreshold = lerp(.5f, .4f, heightValue);
    float angleValue = dot(float3(0, 1, 0), ip.wNormal);
    angleValue = angleValue * 0.5f + 0.5f; // map from [-1,1] to [0,1]
    mossThreshold = lerp(0.7f, mossThreshold, angleValue);
    //mossScale = lerp(5.f, 1.5f, heightValue);
    
    float3 fragPos = ip.wPos.xyz;
    float3 scaledPos = fragPos * noiseScale;

    float layerInfluence = ip.layer / cb_global.test.x;
    float mossTexture = fbm(scaledPos * mossScale);
    
    float thresholdLeft = 1 - mossThreshold;
    float mossFactor = step(mossThreshold, mossTexture * ip.drawMoss);
    if (ip.layer > 0)
    {
        // if large patch of moss, generate noisier fuzz
        if (mossFactor > 0)
        {
            const float fuzzScale = 20;
            float fuzz = smoothNoise(scaledPos * mossScale * fuzzScale);
            const float layerDropoff = 0.25f;
            if (fuzz < 0.5 + layerInfluence * layerDropoff * cb_global.test.z)
            {
                clip(-1);
            }

            // slightly larger patches of color
            fuzz = smoothNoise(scaledPos * mossScale * 3);
            fuzz = stepify(fuzz, 8);
            fuzz = lerp(fuzz, 1, 0.2);
            mossTexture = lerp(mossTexture, stepify(fuzz, 8), 0.9);
        }
        else
        {
            clip(-1);
        }
    }
    mossTexture = lerp(mossTexture, float3(1, 1, 1), 0.1);  // brighten.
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
    
    if (cb_global.test.w == 0.f)
    {
        return views;
    }
    
    ColorCalcOutput material = (ColorCalcOutput) 0;
    ip.drawMoss *= ip.voxelComponents[0] + ip.voxelComponents[1];       // scale with suitable components. This also makes sure no extra layers are present in other materials. IF we want extra layers in another material this might need change...
    material = material.add(colorCalcRock(ip).mul(ip.voxelComponents[0] + ip.voxelComponents[1]));  // Extra layer clipping is done here. Keep this first to save some work.
    material = material.add(colorCalcFoam(ip).mul(ip.voxelComponents[3]));
    
    views.albedo = float4(material.albedo, 1.f);
    views.roughness = material.roughness;
    return views;
}