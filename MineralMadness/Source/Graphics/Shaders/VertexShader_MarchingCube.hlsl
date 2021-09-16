struct input
{
    float3 pos : POSITION;
    float3 norm : NORMAL;
};

struct v2p
{
    float4 hPos : SV_Position;
    float4 vPos : VIEW_POSITION;
    float4 normal : NORMAL;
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
};


v2p main(input ip)
{
    v2p output;
    output.vPos = mul(float4(ip.pos, 1), cb_worldMatrix);
    output.vPos = mul(output.vPos, cb_viewMatrix);

    output.hPos = mul(output.vPos, cb_projMatrix);
    
    output.normal = mul(float4(ip.norm, 0), cb_worldInvTransMatrix);
    output.normal = mul(output.normal, cb_viewMatrix);
    output.normal = normalize(output.normal);
    
    return output;
}