struct v2p
{
    float4 hPos : SV_POSITION;
    float2 uv : TEXCOORD;
};

Texture2D tex_maps : register(t0); 
SamplerState smp : register(s0);

float main(v2p ip) : SV_TARGET
{    
    return tex_maps.Sample(smp, ip.uv).x;
}