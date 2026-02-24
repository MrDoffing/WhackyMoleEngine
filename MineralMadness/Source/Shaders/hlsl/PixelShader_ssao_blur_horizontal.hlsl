// Edge-aware (bilateral) SSAO blur - horizontal pass
// Uses depth and normal to prevent bleeding across discontinuities

#include "Headers/Math.hlsli"

struct v2p
{
    float4 posH : SV_POSITION;
    float2 uv : TEXCOORD;
};

cbuffer SSAOBlurProperties : register(b1)
{
    int cb_samples;
    float cb_deviation;
    float cb_depthSigma;
    float cb_normalPower;
};

Texture2D tex_source : register(t0);
Texture2D tex_viewPosition : register(t1);
Texture2D tex_normal : register(t2);
SamplerState samp : register(s0);

float main(v2p ip) : SV_TARGET
{
    float2 sourceSize;
    tex_source.GetDimensions(sourceSize.x, sourceSize.y);
    float2 uv = ip.uv;
    float2 pixStep = float2(1, 1) / sourceSize.xy;
    int samples = cb_samples;

    float centerDepth = tex_viewPosition.Sample(samp, uv).z;
    float3 centerNormal = tex_normal.Sample(samp, uv).xyz;

    float occlusion = 0;
    float weightSum = 0;
    for (int i = -samples; i <= samples; i++)
    {
        float2 sampleUV = uv + float2(i, 0) * pixStep;
        float f = (float)i / max(samples, 1);
        float spatialWeight = gaussian(f, cb_deviation);

        float sampleDepth = tex_viewPosition.Sample(samp, sampleUV).z;
        float3 sampleNormal = tex_normal.Sample(samp, sampleUV).xyz;

        float depthDiff = abs(centerDepth - sampleDepth);
        float depthSigmaSq = max(cb_depthSigma * cb_depthSigma, 0.0001);
        float depthWeight = exp(-depthDiff * depthDiff / (2.0 * depthSigmaSq));

        float normalDot = saturate(dot(centerNormal, sampleNormal));
        float normalWeight = pow(normalDot, cb_normalPower);

        float weight = spatialWeight * depthWeight * normalWeight;
        weightSum += weight;
        occlusion += tex_source.Sample(samp, sampleUV).r * weight;
    }
    if (weightSum < 0.0001)
        return tex_source.Sample(samp, uv).r;
    return occlusion / weightSum;
}
