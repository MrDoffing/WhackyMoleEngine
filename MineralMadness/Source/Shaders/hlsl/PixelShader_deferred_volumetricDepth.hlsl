struct v2p
{
    float4 hPos : SV_POSITION;
    float2 uv : TEXCOORD;
};

cbuffer ClientSize : register(b0)
{
    float4 cb_size;
};

Texture2D tex_vpos : register(t1);
SamplerState smp;

float main(v2p ip) : SV_TARGET
{
    float2 uv = ip.hPos.xy / cb_size.xy;

	// deferred maps
    float3 vpos = tex_vpos.Sample(smp, uv).xyz; // view space
    float depth = length(vpos.xyz);
    
    return depth;
}