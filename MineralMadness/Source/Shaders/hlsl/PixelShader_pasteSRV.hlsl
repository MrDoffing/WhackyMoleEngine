struct v2p
{
    float4 hPos : SV_POSITION;
    float2 uv : TEXCOORD;
};

Texture2D tex : register(t0);
SamplerState smp;

float4 main(v2p ip) : SV_TARGET
{
    return tex.Sample(smp, ip.uv).rgba;
}