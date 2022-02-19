struct v2p
{
    float4 hPos : SV_POSITION;
    float2 uv : TEXCOORD;
};

cbuffer ClientSize : register(b0)
{
    float4 cb_size;
};
cbuffer ClientSize : register(b2)
{
    float4 cb_volumetricLightTextureSize;
};

Texture2D<float4> tex_volumetricLight : register(t0);
Texture2D<float4> tex_vpos : register(t1);
SamplerState smp;

static const int prop = 4; // texture scale compared to screen size (1/x)

float4 main(v2p ip) : SV_TARGET
{
    float2 uv = ip.hPos.xy / cb_size.xy;
    
    // sample current fragment depth
    float frag_depth = tex_vpos.Load(int3(ip.hPos.xy, 0)).z; // view space
    
    float2 volTextureSize = cb_volumetricLightTextureSize.xy;
    int2 volIdx = int2(ip.hPos.xy / prop) * prop;

    // sample vol fragment color
    float3 volumetricFragColors[5] = { float3(0, 0, 0), float3(0, 0, 0), float3(0, 0, 0), float3(0, 0, 0), float3(0, 0, 0) };
    volumetricFragColors[0] = tex_volumetricLight.Load(int3(ip.hPos.xy / prop, 0)).rgb;
    // sample average depth for vol fragment
    float volumetricFragDepths[5] = { 0, 0, 0, 0, 0 };
    for (int ix = 0; ix < prop; ix++)
        for (int iy = 0; iy < prop; iy++)
            volumetricFragDepths[0] += tex_vpos.Load(int3(volIdx + int2(ix, iy), 0)).z;
    volumetricFragDepths[0] /= prop * prop;
    
    // check depth difference
    if (abs(frag_depth - volumetricFragDepths[0]) > 0.02f)
    {
        // define adjacent fragments
        int2 offsets[5] =
        {
            int2(0, 0),
            int2(0, 1),
            int2(0, -1),
            int2(1, 0),
            int2(-1, 0)
        };
        
        // refine edge
        float weightSum = 0;
        float3 colorSum = float3(0, 0, 0);
        for (int i = 0; i < 5; i++)
        {
            if (i != 0)
            {
                // sample average depth for surrounding vol fragment
                for (int ix = 0; ix < prop; ix++)
                    for (int iy = 0; iy < prop; iy++)
                        volumetricFragDepths[i] += tex_vpos.Load(int3(volIdx + offsets[i] * prop + int2(ix, iy), 0)).z;
                volumetricFragDepths[i] /= prop * prop;
                // sample vol color for fragment
                volumetricFragColors[i] = tex_volumetricLight.Load(int3(ip.hPos.xy / prop + offsets[i], 0)).rgb;
            }
            
            float weight = exp(-abs(volumetricFragDepths[i] - frag_depth) * 10);
            weightSum += weight;
            colorSum += volumetricFragColors[i] * weight;
        }
        colorSum /= weightSum;
        return float4(colorSum, 1.f);
    }
    else
        return float4(volumetricFragColors[0], 1.0f);
}