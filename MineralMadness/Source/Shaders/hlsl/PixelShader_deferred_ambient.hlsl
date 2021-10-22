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

Texture2D tex_maps[6] : register(t0);
SamplerState smp;

float4 main(v2p ip) : SV_TARGET
{
    float2 uv = ip.uv;

	// deferred maps
    float3 albedo = tex_maps[0].Sample(smp, uv).xyz;
    float3 normal = normalize(tex_maps[1].Sample(smp, uv).xyz);
    float4 specular = tex_maps[2].Sample(smp, uv);
    float3 specularReflection = specular.xyz;
    float specularIntensity = specular.w;
    float3 wpos = tex_maps[3].Sample(smp, uv).xyz;
    float4 refraction = tex_maps[4].Sample(smp, uv);
    float ssaoFactor = tex_maps[5].Sample(smp, uv).x;
	// ambient
    float3 ambientColor = cb_ambient.xyz;
    float ambientFactor = cb_ambient.w;
    ambientColor *= ssaoFactor;

	// lighting (ambient)
    float3 col = albedo * ambientColor * ambientFactor; // ambient
    
    return float4(col, 1.0f);
}