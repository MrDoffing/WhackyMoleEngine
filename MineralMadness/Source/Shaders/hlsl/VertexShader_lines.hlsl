#include "Headers/Common.hlsli"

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
    CameraMatrices cb_camMatrices;
};

V2P main(Line ip)
{
    V2P output;
    output.hPos = mul(float4(ip.Position, 1), cb_camMatrices.viewProjMatrix);
    output.Color = ip.Color;
    
    return output;
}