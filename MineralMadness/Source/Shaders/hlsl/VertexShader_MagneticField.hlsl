#include "Headers/Common.hlsli"

struct VertexInput
{
    float3 pos : POSITION;
    float2 uv : TEXCOORD;
    float3 norm : NORMAL;
};

struct materialColor
{
    float4 color : DIFFUSE;
    float roughness : ROUGHNESS;
    float metallicness : METALLICNESS;
    float4 emission : EMISSION;
};

struct PerInstance
{
    float4x4 worldMatrix : WORLD;
    float4x4 invTraWorldMatrix : INVTRAWORLD;
    float3 color : COLOR;
};

struct v2p
{
    float4 hPos : SV_Position;
    float3 vNormal : NORMAL;
};

//cbuffer matrixBuffer : register(b0)
//{
//    ObjectMatrices cb_objMatrices;
//};

cbuffer camBuffer : register(b1)
{
    CameraMatrices cb_camMatrices;
};

v2p main(VertexInput ip, materialColor ipMat, PerInstance instanceData)
{
    v2p output;
    
    output.hPos = mul(float4(ip.pos, 1), instanceData.worldMatrix); // world space
    output.hPos = mul(output.hPos, cb_camMatrices.viewMatrix); // view space
    output.hPos = mul(output.hPos, cb_camMatrices.projMatrix);
    
    output.vNormal = mul(float4(ip.norm, 0), instanceData.invTraWorldMatrix).xyz; // world space
    output.vNormal = mul(float4(output.vNormal, 0), cb_camMatrices.viewMatrix).xyz; // view space
    output.vNormal = normalize(output.vNormal.xyz);
    
    // todo: color and stuff?
    
    return output;
}