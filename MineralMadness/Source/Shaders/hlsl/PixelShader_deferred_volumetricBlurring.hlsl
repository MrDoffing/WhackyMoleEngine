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

static int prop = 4; // texture scale compared to screen size (1/x)

float4 main(v2p ip) : SV_TARGET
{
    float2 uv = ip.hPos.xy / cb_size.xy;
    
	// sample textures
    float3 volLight = tex_volumetricLight.Load(int3(ip.hPos.xy / prop, 0)).rgb; // view space
    
    float frag_depth = tex_vpos.Load(int3(ip.hPos.xy, 0)).z; // view space
    
    float2 volTextureSize = cb_volumetricLightTextureSize.xy;
    int2 volIdx = int2(ip.hPos.xy / prop) * prop;
    float texMid_depth = tex_vpos.Load(int3(volIdx, 0)).z;
    
    if (true || abs(frag_depth - texMid_depth) > 0.3f)
    {
        int2 offsets[9] =
        {
            int2(0, 0),
            int2(0, 1),
            int2(0, -1),
            int2(1, 0),
            int2(-1, 0),
            int2(1, 1),
            int2(-1, 1),
            int2(1, -1),
            int2(-1, -1),
        };
    
        float weightSum = 0;
        float3 colorSum = float3(0, 0, 0);
        
        int depthTexOffset = 3;
        for (int i = 0; i < 9; i++)
        {
            float volDepths1 = tex_vpos.Load(int3(volIdx + offsets[i] * prop + int2(-depthTexOffset, 0), 0)).z;
            float volDepths2 = tex_vpos.Load(int3(volIdx + offsets[i] * prop + int2(depthTexOffset, 0), 0)).z;
            float volDepths3 = tex_vpos.Load(int3(volIdx + offsets[i] * prop + int2(0, depthTexOffset), 0)).z;
            float volDepths4 = tex_vpos.Load(int3(volIdx + offsets[i] * prop + int2(0, -depthTexOffset), 0)).z;
            
            float volDepths = (volDepths1 + volDepths2 + volDepths3 + volDepths4) / 4;
            
            float3 volLightColor = tex_volumetricLight.Load(int3(ip.hPos.xy / prop + offsets[i], 0)).rgb;
            
            float weight = exp(-abs(volDepths - frag_depth) * 10);
            weightSum += weight;
            colorSum += volLightColor * weight;
        }
        colorSum /= weightSum;
        return float4(colorSum, 1.f);
    }
    else
        return float4(volLight, 1.0f);
}