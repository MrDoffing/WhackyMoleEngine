#define LIGHT_DIR normalize(float3(-1, -2, -2));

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

Texture2D tex_maps[5] : register(t0);
SamplerState smp;

float4 main(float4 hpos : SV_POSITION) : SV_TARGET
{
    float2 uv = hpos.xy / cb_size.xy;

	// deferred maps
    float3 albedo = tex_maps[0].Sample(smp, uv).xyz;
    float3 normal = tex_maps[1].Sample(smp, uv).xyz;
    float4 specular = tex_maps[2].Sample(smp, uv);
    float3 specularReflection = specular.xyz;
    float specularIntensity = specular.w;
    float3 wpos = tex_maps[3].Sample(smp, uv).xyz;
    float4 refraction = tex_maps[4].Sample(smp, uv);

    float3 toLight = -LIGHT_DIR;
    float3 toCam = normalize(cb_cam_position.xyz - wpos);

	// ambient
    float3 ambientColor = float3(1.f, 1.f, 1.f);
    float ambientFactor = 0.2f;

	// diffuse
    float3 diffuseColor = float3(1.f, 1.f, 1.f);
    float diffuseFactor = max(dot(toLight, normal), 0);
    
	// specular
    float3 specularColor = float3(0.2, 0.2, 0.2);
    float3 specularFactor = 0;
    if (diffuseFactor > 0)
    {
        float3 reflectedLight = normalize(reflect(-toLight, normal));
        specularFactor = max(dot(reflectedLight, toCam), 0.0f); // Falloff
        specularFactor = pow(specularFactor, specularIntensity); // Clamp
    }

	// lighting
    float3 col = albedo * ambientColor * ambientFactor; // ambient
    col += albedo * diffuseColor * diffuseFactor; // diffuse
    col += specularColor * specularReflection * specularFactor; //specular
    return float4(col, 1.0f);
}