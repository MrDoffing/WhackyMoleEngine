#include "Headers/Common.hlsli"

struct VertexInput
{
    float3 pos : POSITION;
    float3 norm : NORMAL;
};

struct v2p
{
    float4 hPos : SV_Position;
    float4 vPos : VIEW_POSITION;
    float4 wPos : WORLD_POSITION;
    float3 vNormal : NORMAL;
    float3 wNormal : WORLD_NORMAL;
};

cbuffer matrixBuffer : register(b0)
{
    ObjectMatrices cb_objMatrices;
};

cbuffer camBuffer : register(b1)
{
    CameraMatrices cb_camMatrices;
};

v2p main(VertexInput vertex)
{
    v2p output;
    output.wPos = mul(float4(vertex.pos, 1), cb_objMatrices.worldMatrix); // world space
    output.wNormal = mul(float4(vertex.norm, 0), cb_objMatrices.worldInvTransMatrix).xyz; // world space

    output.vPos = mul(output.wPos, cb_camMatrices.viewMatrix); // view space
    output.hPos = mul(output.vPos, cb_camMatrices.projMatrix); // homogenous space
    output.hPos.z -= 0.000001f;

    output.vNormal = mul(float4(output.wNormal, 0), cb_camMatrices.viewMatrix).xyz; // view space
    output.vNormal = normalize(output.vNormal);

    return output;
}
