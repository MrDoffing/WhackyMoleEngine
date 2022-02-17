struct v2p
{
    float4 hPos : SV_POSITION;
    float2 uv : TEXCOORD;
};

cbuffer ClientSize : register(b0)
{
    float4 cb_size;
};
cbuffer CameraProperties : register(b1)
{
    float4 cb_cam_position;
    float4 cb_cam_forward;
    float4 cb_cam_up;
    float4 cb_cam_right;
}
cbuffer AmbientBuffer : register(b2)
{
    float4 cb_ambient; // xyz color, w factor
}
cbuffer VolymetricLightSettings : register(b3)
{
    int cb_vls_pointlight_samples;
    int cb_vls_spotlight_samples;
    float cb_vls_pointlight_fogIntensity;
    float cb_vls_spotlight_fogIntensity;
    float cb_vls_absorbptionCoefficient_toEye;
    float cb_vls_pointlight_absorbptionCoefficient;
    float cb_vls_spotlight_absorbptionCoefficient;
    float cb_vls_scatteringDeltaDistance;
    float4 cb_vls_fogColor;
};

Texture2D tex_albedo : register(t0);
Texture2D tex_ao : register(t1);
Texture2D tex_emission : register(t2);
Texture2D tex_vpos : register(t3);
SamplerState smp;

float4 main(v2p ip) : SV_TARGET
{
    float2 uv = ip.uv;

	// deferred maps
    float3 albedo = tex_albedo.Sample(smp, uv).xyz;
    float ssaoFactor = tex_ao.Sample(smp, uv).x;
    float3 emission = tex_emission.Sample(smp, uv).rgb;
    float3 vpos = tex_vpos.Sample(smp, uv).xyz;

	// ambient
    float3 ambientColor = cb_ambient.xyz;
    float ambientFactor = cb_ambient.w;
    ambientColor *= ssaoFactor;

	// lighting (ambient)
    float3 col = albedo * ambientColor * ambientFactor; // ambient
    
    // Emission
    col += emission;
    
    col *= exp(-length(vpos) * cb_vls_absorbptionCoefficient_toEye);
    
    return float4(col, 1.0f);
}