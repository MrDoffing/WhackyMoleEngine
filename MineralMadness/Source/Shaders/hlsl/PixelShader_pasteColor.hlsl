struct v2p
{
    float4 hPos : SV_POSITION;
};

cbuffer data : register(b0)
{
    float4 cb_color;
};

float4 main(v2p ip) : SV_TARGET
{
    return cb_color;
}