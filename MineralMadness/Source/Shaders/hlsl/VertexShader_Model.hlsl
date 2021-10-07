struct input
{
    float3 pos : POSITION;
    float2 uv : TEXCOORD;
    float3 norm : NORMAL;
};

struct materialColor
{
    float4 color : DIFFUSE;
    float4 specular : SPECULAR;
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

cbuffer matrixBuffer : register(b0)
{
    float4x4 cb_worldMatrix;
    float4x4 cb_worldInvTransMatrix;
};

cbuffer camBuffer : register(b1)
{
    float4x4 cb_viewMatrix;
    float4x4 cb_projMatrix;
    float4x4 cb_viewProjMatrix;
};

v2p main(input ip, materialColor mc)
{
    v2p output;
    output.wPos = mul(float4(ip.pos, 1), cb_worldMatrix);
    output.hPos = mul(output.wPos, cb_viewProjMatrix);
    output.uv = ip.uv;
    output.normal = mul(float4(ip.norm, 0), cb_worldInvTransMatrix).xyz;
    output.normal = normalize(output.normal);
    output.color = mc.color;
    output.specular = mc.specular;

    return output;
}