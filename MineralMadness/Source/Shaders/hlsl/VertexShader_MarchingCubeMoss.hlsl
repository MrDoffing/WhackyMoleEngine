#include "Headers/Terrain.hlsli"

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
    float voxelComponents[NR_VOXEL_COMPONENTS] : VOXELCOMPONENT;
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
    TerrainInfo cb_terrain;
}

v2p main(VertexInput vertex, MaterialInput material)
{
    v2p output = (v2p)0;
    
    output.wPos = mul(float4(vertex.pos, 1), cb_objMatrices.worldMatrix); // world space
    output.wNormal = mul(float4(vertex.norm, 0), cb_objMatrices.worldInvTransMatrix).xyz; // world space
    output.wNormal = normalize(output.wNormal);
    output.color = material.color;
    output.roughness = material.roughness;
    output.metallicness = material.metallicness;
    
    output.vPos = mul(output.wPos, cb_camMatrices.viewMatrix); // view space
    output.hPos = mul(output.vPos, cb_camMatrices.projMatrix); // homogenous space
    
    output.vNormal = mul(float4(output.wNormal, 0), cb_camMatrices.viewMatrix).xyz; // view space
    output.vNormal = normalize(output.vNormal);
    
    float drawMoss = 1.f;
    for (int i = 0; i < NR_DIGGHOLES; i++)
    {
        if (cb_terrain.diggHoles[i].w == 0)
            continue;
        
        float v = pointInSphere(output.wPos.xyz, cb_terrain.diggHoles[i].xyz, cb_terrain.diggHoles[i].w);
        v = pow(v, 3);

        drawMoss = min(drawMoss, v);
    }   
    output.drawMoss = drawMoss;
    
    output.voxelComponents = material.voxelComponents;
    
    return output;
}
