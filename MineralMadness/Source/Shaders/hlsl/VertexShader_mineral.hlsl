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
    float2 uv : TEXCOORD;
    float3 vNormal : NORMAL;
    float4 color : DIFFUSE;
    float roughness : ROUGHNESS;
    float metallicness : METALLICNESS;
};

cbuffer ModelMatrixBuffer : register(b0)
{
    float4x4 cb_worldMatrix;
    float4x4 cb_invTraWorldMatrix;
}

cbuffer camBuffer : register(b1)
{
    float4x4 cb_viewMatrix;
    float4x4 cb_projMatrix;
    float4x4 cb_viewProjMatrix;
};

v2p main(Vertex ip, Material mc /*, PerInstance instanceData*/)
{
    v2p output;
    output.vPos = mul(float4(ip.pos, 1), cb_worldMatrix); // view space
    output.vPos = mul(output.vPos, cb_viewMatrix); // view space
    output.hPos = mul(output.vPos, cb_projMatrix); // homogenous space
    output.uv = ip.uv;
    output.vNormal = mul(float4(ip.norm, 0), cb_invTraWorldMatrix).xyz; // world space
    output.vNormal = mul(float4(output.vNormal, 0), cb_viewMatrix).xyz; // view space
    output.vNormal = normalize(output.vNormal.xyz);
    output.color = mc.color;
    output.roughness = mc.roughness;
    output.metallicness = mc.metallicness;

    return output;
}