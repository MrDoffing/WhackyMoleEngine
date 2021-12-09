struct v2p
{
    float4 posH : SV_POSITION;
    float2 uv : TEXCOORD;
};

//cbuffer ClientSize : register(b0)
//{
//    float4 cb_size;
//};
cbuffer GlowProperties : register(b1)
{
    int cb_samples;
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
    float2 sourceSize;
    tex_source.GetDimensions(sourceSize.x, sourceSize.y);
    float2 uv = ip.uv;
    float2 pixStep = float2(1, 1) / sourceSize.xy;
    int samples = cb_samples;
    float3 color = float3(0, 0, 0);
    float weightSum = 0;
    for (int i = -samples; i <= samples; i++)
    {
        float f = (float) i / (samples);
        float weight = gaussian(f, cb_deviation);
        weightSum += weight;
        color += tex_source.Sample(samp, uv + float2(0, i) * pixStep) * weight;
    }
    color /= weightSum;
    return float4(color, 1.0f);
}