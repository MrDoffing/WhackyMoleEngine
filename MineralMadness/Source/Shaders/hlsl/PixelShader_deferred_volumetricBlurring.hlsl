struct v2p
{
    float4 hPos : SV_POSITION;
    float2 uv : TEXCOORD;
};

cbuffer ClientSize : register(b0)
{
    float4 cb_size;
};

Texture2D<float4> tex_volumetricLight : register(t0);
Texture2D<float4> tex_vpos : register(t1);
Texture2D<float> tex_volDepth : register(t2);
SamplerState smp;

static const float weightStrength = 5;
static const float depthDifferenceThreshold = 0.03f;
static const int size = 3;
static const int halfSize = size / 2;

float4 main(v2p ip) : SV_TARGET
{
    float2 uv = ip.hPos.xy / cb_size.xy;
    
    // Calc proportion
    uint2 volSize;
    tex_volumetricLight.GetDimensions(volSize.x, volSize.y); // get texture size
    float2 proportion = cb_size.xy / volSize;
    
    // sample current fragment depths
    float frag_depth = length(tex_vpos.Load(int3(ip.hPos.xy, 0)).xyz); // fragment depth
    float vol_depth = tex_volDepth.Load(int3(ip.hPos.xy / proportion, 0)); // volumetric depth
    
    // check depth difference
    if (abs(frag_depth - vol_depth) > depthDifferenceThreshold)
    {
        // refine edge
        float weightSum = 0;
        float3 colorSum = float3(0, 0, 0);
        for (int ix = -halfSize; ix <= halfSize; ix++)
        {
            for (int iy = -halfSize; iy <= halfSize; iy++)
            {
                float volDepth = tex_volDepth.Load(int3(ip.hPos.xy / proportion + int2(ix, iy), 0));
                float3 volColor = tex_volumetricLight.Load(int3(ip.hPos.xy / proportion + int2(ix, iy), 0)).rgb;
            
                float weight = exp(-abs(volDepth - frag_depth) * weightStrength);
                weightSum += weight;
                colorSum += volColor * weight;
            }
        }
        colorSum /= weightSum;
        return float4(colorSum, 1.f);
    }
    else
    {
        float3 volColor = tex_volumetricLight.Load(int3(ip.hPos.xy / proportion, 0)).rgb;
        return float4(volColor, 1.0f);
    }
}