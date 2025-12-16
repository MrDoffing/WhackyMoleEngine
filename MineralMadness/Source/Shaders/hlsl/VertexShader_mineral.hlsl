#include "Headers/Common.hlsli"

struct Vertex
{
    float3 pos : POSITION;
    float2 uv : TEXCOORD;
    float3 norm : NORMAL;
};

struct Material
{
    float4 color : DIFFUSE;
    float roughness : ROUGHNESS;
    float metallicness : METALLICNESS;
    float4 emission : EMISSION;
};

//struct PerInstance
//{
//    float4x4 worldMatrix : WORLD;
//    float4x4 invTraWorldMatrix : INVTRAWORLD;
//    float3 color : COLOR;
//};

struct v2p
{
    float4 hPos : SV_Position;
    float4 vPos : VIEW_POSITION;
    float4 wPos : WORLD_POSITION;
    float3 oPos : OBJECT_POSITION;
    float2 uv : TEXCOORD;
    float3 vNormal : NORMAL;
    float4 color : DIFFUSE;
    float roughness : ROUGHNESS;
    float metallicness : METALLICNESS;
    float localHeight : LOCALHEIGHT;
};

cbuffer matrixBuffer : register(b0)
{
    ObjectMatrices cb_objMatrices;
};

cbuffer camBuffer : register(b1)
{
    CameraMatrices cb_camMatrices;
};

v2p main(Vertex ip, Material mc /*, PerInstance instanceData*/)
{
    v2p output;
    output.wPos = mul(float4(ip.pos, 1), cb_objMatrices.worldMatrix); // world space
    output.vPos = mul(output.wPos, cb_camMatrices.viewMatrix); // view space
    output.hPos = mul(output.vPos, cb_camMatrices.projMatrix); // homogenous space
    float4 oPosTemp = mul(float4(0, 0, 0, 1), cb_objMatrices.worldMatrix); // object space in world space?
    output.oPos = oPosTemp.xyz;
    output.uv = ip.uv;
    
    output.vNormal = mul(float4(ip.norm, 0), cb_objMatrices.worldInvTransMatrix).xyz; // world space
    output.vNormal = mul(float4(output.vNormal, 0), cb_camMatrices.viewMatrix).xyz; // view space
    output.vNormal = normalize(output.vNormal.xyz);
    output.color = mc.color;
    output.roughness = mc.roughness;
    output.metallicness = mc.metallicness;
    output.localHeight = ip.pos.z;
    return output;
}