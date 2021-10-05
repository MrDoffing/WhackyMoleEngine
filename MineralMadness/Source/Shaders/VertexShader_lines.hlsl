struct Line
{
    float3 Position : POSITION;
    float3 Color : COLOR;
};

struct V2P
{
    float4 hPos : SV_POSITION;
    float3 Color : COLOR;
};

cbuffer camBuffer : register(b1)
{
    float4x4 cb_viewMatrix;
    float4x4 cb_projMatrix;
    float4x4 cb_viewProjMatrix;
};

V2P main(Line ip)
{
    V2P output;
    output.hPos = mul(float4(ip.Position, 1), cb_viewProjMatrix);
    output.Color = ip.Color;
    
    return output;
}