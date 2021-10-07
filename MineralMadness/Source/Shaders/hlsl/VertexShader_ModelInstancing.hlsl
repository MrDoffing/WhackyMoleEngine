struct Vertex
{
    float3 pos : POSITION;
    float2 uv : TEXCOORD;
    float3 norm : NORMAL;
};

struct Material
{
    float4 color : DIFFUSE;
    float4 specular : SPECULAR;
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
    float4 wPos : VIEW_POSITION;
    float2 uv : TEXCOORD;
    float3 normal : NORMAL;
    float4 color : DIFFUSE;
    float4 specular : SPECULAR;
};

cbuffer camBuffer : register(b1)
{
    float4x4 cb_viewMatrix;
    float4x4 cb_projMatrix;
    float4x4 cb_viewProjMatrix;
};

v2p main(Vertex ip, Material mc, PerInstance instanceData)
{
    v2p output;
    output.wPos = mul(float4(ip.pos, 1), instanceData.worldMatrix);
    output.hPos = mul(output.wPos, cb_viewProjMatrix);
    output.uv = ip.uv;
    output.normal = mul(float4(ip.norm, 0), instanceData.invTraWorldMatrix).xyz;
    output.normal = normalize(output.normal);
    output.color = mc.color * float4(instanceData.color, 1);
    output.specular = mc.specular;

    return output;
}