struct v2p
{
    float4 hPos : SV_POSITION;
    float2 uv : TEXCOORD;
};

cbuffer VolymetricLightSettings : register(b3)
{
    int cb_volymetricSamples;
    float cb_fogIntensity;
    float2 cb_padding_VolymetricLightSettings;
    float4 cb_fogColor;
};

Texture2D tex_volumetricLight : register(t0);
SamplerState smp : register(s0);

float4 main(v2p ip) : SV_TARGET
{
    //float2 uv = ip.uv;
    
    //float3 fogColor = cb_fogColor.rgb;
    //float fog = tex_volumetricLight.Sample(smp, uv).x;
    
    ////float factor = sqrt(max(fog, 0));
    //float factor = 1 - 1 / (fog + 1);
    
    //return float4(fogColor, factor);
    
    float2 uv = ip.uv;
    
    float3 fogColor = cb_fogColor.rgb;
    float4 volLight = tex_volumetricLight.Sample(smp, uv);
    
    //float factor = sqrt(max(fog, 0));
    //float factor = 1 - 1 / (fog + 1);
    
    return float4(volLight.rgb, volLight.a);
}