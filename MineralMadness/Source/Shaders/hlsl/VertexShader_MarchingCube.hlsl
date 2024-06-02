#include "Headers/Common.hlsli"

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
};

struct v2p
{
    float4 hPos : SV_Position;
    float4 vPos : VIEW_POSITION;
    float3 vNormal : NORMAL;
    float3 color : COLOR0;
    float roughness : ROUGHNESS;
    float metallicness : METALLICNESS;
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
}

float easeInCubic(float x)
{
    return x * x;
}

float easeOutCubic(float x)
{
    return 1 - pow(1 - x, 3);
}

v2p main(VertexInput vertex, MaterialInput material)
{
    v2p output;
    output.vPos = mul(float4(vertex.pos, 1), cb_objMatrices.worldMatrix); // world space
    output.vNormal = mul(float4(vertex.norm, 0), cb_objMatrices.worldInvTransMatrix).xyz; // world space
    output.color = material.color;
    output.roughness = material.roughness;
    output.metallicness = material.metallicness;

    //// set color while position and normal is in worldSpace
    //int colorIndex = 3 - floor(output.vPos.y * cb_terrainHightInv * 4);
    //float angle = dot(float3(0, 1, 0), output.vNormal);
    //if (angle > cb_colorLimits.x)
    //{
    //    output.color = cb_colorFloor[colorIndex].xyz;
    //}
    //else if (angle > cb_colorLimits.y)
    //{
    //    float inter = (angle - cb_colorLimits.y) / (cb_colorLimits.x - cb_colorLimits.y);
    //    if (inter < 0.5f)
    //        output.color = lerp(cb_colorCeil[colorIndex], cb_colorWall[colorIndex], easeInCubic(inter * 2)).xyz;
    //    else
    //        output.color = lerp(cb_colorWall[colorIndex], cb_colorFloor[colorIndex], easeInCubic(inter * 2 - 1)).xyz;
    //        
    //    //output.color = cb_colorWall,xyz;  // without interpolating
    //}
    //else
    //{
    //    output.color = cb_colorCeil[colorIndex].xyz;
    //}
    
    
    output.vPos = mul(output.vPos, cb_camMatrices.viewMatrix); // view space
    output.hPos = mul(output.vPos, cb_camMatrices.projMatrix); // homogenous space
    
    output.vNormal = mul(float4(output.vNormal, 0), cb_camMatrices.viewMatrix).xyz; // view space
    output.vNormal = normalize(output.vNormal);
    
    return output;
}
