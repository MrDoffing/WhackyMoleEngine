struct VertexInput
{
    float3 pos : POSITION;
    float3 norm : NORMAL;
};

struct v2p
{
    float4 hPos : SV_Position;
    float4 vPos : VIEW_POSITION;
    float3 vNormal : NORMAL;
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

v2p main(VertexInput vertex)
{
    v2p output;
    output.vPos = mul(float4(vertex.pos, 1), cb_worldMatrix); // world space
    output.vPos = mul(output.vPos, cb_viewMatrix); // view space
    output.hPos = mul(output.vPos, cb_projMatrix); // homogenous space
    output.vNormal = mul(float4(vertex.norm, 0), cb_worldInvTransMatrix).xyz; // world space
    output.vNormal = mul(float4(output.vNormal, 0), cb_viewMatrix).xyz; // view space
    output.vNormal = normalize(output.vNormal);
    
    return output;
}
