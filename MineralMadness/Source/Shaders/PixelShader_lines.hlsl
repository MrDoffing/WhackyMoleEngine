struct V2P
{
    float4 hPos : SV_POSITION;
    float3 Color : COLOR;
};

float4 main(V2P ip) : SV_TARGET
{
    return float4(ip.Color, 1);
}