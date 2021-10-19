struct v2p
{
    float4 hPos : SV_POSITION;
    float2 uv : TEXCOORD;
};

cbuffer ClientSize : register(b0)
{
    float4 cb_size;
};

cbuffer SSAOKernels : register(b3)
{
    float3 kernels[16];
}

Texture2D tex_maps[5] : register(t0);
Texture2D tex_ssao_random : register(t6);
SamplerState smp : register(s0);


float4 main(v2p ip) : SV_TARGET
{
    float2 uv = ip.uv;

    float3 normal = tex_maps[1].Sample(smp, uv*10).xyz;
    float3 wpos = tex_maps[3].Sample(smp, uv).xyz;

    return float4(tex_ssao_random.Sample(smp, uv * cb_size.x / 4).xyz, 1);
}