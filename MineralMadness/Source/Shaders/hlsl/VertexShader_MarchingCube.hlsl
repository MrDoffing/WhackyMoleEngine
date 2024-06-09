#include "Headers/Common.hlsli"

#define NR_VOXEL_COMPONENTS 4

struct VertexInput 
{
    float3 pos : POSITION;
    float3 norm : NORMAL;
};
struct MaterialInput 
{
    float3 color : COLOR;
    float roughness : ROUGHNESS;
    float metallicness : METALLICNESS;
    float4 voxelComponents : VOXELCOMPONENT;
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

cbuffer matrixBuffer : register(b0)
{
    ObjectMatrices cb_objMatrices;
};

cbuffer camBuffer : register(b1)
{
    CameraMatrices cb_camMatrices;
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

float easeInCubic(float x)
{
    return x * x;
}

float easeOutCubic(float x)
{
    return 1 - pow(1 - x, 3);
}

float pointInSphere(float3 p, float3 sphereCenter, float sphereRadius)
{
    // Calculate the distance from the point to the center of the sphere
    float distanceToCenter = length(p - sphereCenter);

    // Check if the point is within the sphere
    if (distanceToCenter > sphereRadius)
    {
        // Point is outside the sphere
        return 1.0;
    }

    // Compute the normalized distance to the border
    float normalizedDistance = distanceToCenter / sphereRadius;

    return normalizedDistance;
}

float stepify(float value, int steps)
{
    value = steps * value;
    value = round(value);
    value /= steps;
    return value;
}

float getElement(float4 v, int el)
{
    switch (el)
    {
        case 0:
            return v.x;
        case 1:
            return v.y;
        case 2:
            return v.z;
        case 3:
            return v.w;   
        default:
            return 0.f;
    }
}

v2p main(VertexInput vertex, MaterialInput material)
{
    v2p output;
    
    output.wPos = mul(float4(vertex.pos, 1), cb_objMatrices.worldMatrix); // world space
    output.wNormal = mul(float4(vertex.norm, 0), cb_objMatrices.worldInvTransMatrix).xyz; // world space
    output.color = material.color;
    output.roughness = material.roughness;
    output.metallicness = material.metallicness;

    
    
    output.vPos = mul(output.wPos, cb_camMatrices.viewMatrix); // view space
    output.hPos = mul(output.vPos, cb_camMatrices.projMatrix); // homogenous space
    
    output.vNormal = mul(float4(output.wNormal, 0), cb_camMatrices.viewMatrix).xyz; // view space
    output.vNormal = normalize(output.vNormal);
    
    float drawMoss = 1.f;
    for (int i = 0; i < 20; i++)
    {
        if (cb_diggHoles[i].w == 0)
            continue;
        
        float v = pointInSphere(output.wPos.xyz, cb_diggHoles[i].xyz, cb_diggHoles[i].w);
        v = pow(v, 3);        

        drawMoss = min(drawMoss, v);
    }
    output.drawMoss = drawMoss;
    
    
    for (int j = 0; j < NR_VOXEL_COMPONENTS; j++)
        output.voxelComponents[j] = 0;
    
    int index;
    float weight;
    
    for (int k = 0; k < NR_VOXEL_COMPONENTS; k++)
    {
        float val = getElement(material.voxelComponents, k);
        index = floor(val);
        weight = frac(val);
        
        switch (index) // equivalent to output.voxelComponents[index] = weight, but fixes stupid l-value restriction
        {
            case 0:
                output.voxelComponents[0] = weight;
                break;
            case 1:
                output.voxelComponents[1] = weight;
                break;
            case 2:
                output.voxelComponents[2] = weight;
                break;
            case 3:
                output.voxelComponents[3] = weight;
                break;
            // Add more cases if you have more components
            default:
                // Handle unexpected indices
                break;
        }
    }
    return output;
}
