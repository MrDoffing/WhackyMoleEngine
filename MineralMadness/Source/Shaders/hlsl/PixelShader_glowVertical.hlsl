struct v2p
{
    float4 posH : SV_POSITION;
    float2 uv : TEXCOORD;
};

cbuffer GlowProperties : register(b0)
{
    int cb_size;
    float cb_deviation;
};

Texture2D tex_source : TEXTURE : register(t0);
SamplerState samp : SAMPLER : register(s0);
#define E 2.71828182846
#define PI 3.14159265359
float gaussian(float x, float dev)
{
    float f1 = 1.f / (dev * sqrt(2 * PI));
    float f2 = -0.5f * pow(x / dev, 2);
    return f1 * pow(E, f2);

}

float4 main(v2p ip) : SV_TARGET
{
    int samples = cb_size;
    float3 color = float3(0, 0, 0);
    float weightSum = 0;
    for (int i = -samples; i <= samples; i++)
    {
        float f = (float) i / (samples);
        float weight = gaussian(f, cb_deviation);
        weightSum += weight;
        color += tex_source.Load(int3(ip.posH.x, ip.posH.y + i, 0)) * weight;
    }
    color /= weightSum;
    return float4(color, 1.0f);
}