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

#define LIGHT_COUNT 32
struct Light
{
    float3 position;
    float radius;
    float4 diffuseColor;
    float4 specularColor;
};
cbuffer LightData : register(b2)
{
    int cb_light_count;
    int3 cb_padding;
    Light cb_lights[LIGHT_COUNT];
}

cbuffer SSAOKernels : register(b3)
{
    float3 kernels[16];
}

Texture2D tex_maps[5] : register(t0);
SamplerState smp;

#define HalfPI 1.570796327f

float3 lighting(Light light, float3 wpos, float3 albedo, float3 normal, float4 specularReflectionAndIntensity, float3 toCam)
{
    float3 toLight = light.position - wpos;
    float toLightDistance = length(toLight);
    toLight /= toLightDistance; // normalize

    // distance
    float distanceFactor = saturate(toLightDistance / light.radius);
    //distanceFactor = 1 - distanceFactor * distanceFactor;
    distanceFactor = 1 - sqrt(sin(distanceFactor * HalfPI)); // light falloff (attenuation)
    
    // diffuse
    float3 diffuseColor = light.diffuseColor.rgb;
    float diffuseFactor = saturate(dot(toLight, normal));

    // specular
    float3 specularColor = light.specularColor.rgb;
    float3 specularFactor = 0;
    if (diffuseFactor > 0)
    {
        float3 reflectedLight = reflect(-toLight, normal);
        specularFactor = saturate(dot(reflectedLight, toCam)); // Falloff
        specularFactor = pow(specularFactor, specularReflectionAndIntensity.w); // Clamp
    }
    
    // lighting (diffuse and specular)
    float3 col = float3(0, 0, 0);
    col += albedo * diffuseColor * diffuseFactor; // diffuse
    col += specularColor * specularReflectionAndIntensity.rgb * specularFactor; //specular
    col *= distanceFactor;
    return col;
}

float4 main(v2p ip) : SV_TARGET
{
    float2 uv = ip.uv;

	// deferred maps
    float3 albedo = tex_maps[0].Sample(smp, uv).xyz;
    float3 normal = tex_maps[1].Sample(smp, uv).xyz;
    float4 specular = tex_maps[2].Sample(smp, uv);
    float3 specularReflection = specular.xyz;
    float specularIntensity = specular.w;
    float3 wpos = tex_maps[3].Sample(smp, uv).xyz;
    float4 refraction = tex_maps[4].Sample(smp, uv);

    float3 toCam = normalize(cb_cam_position.xyz - wpos.xyz);
    
    float3 col = float3(0, 0, 0);
    for (int i = 0; i < cb_light_count; i++)
    {
        col += lighting(cb_lights[i], wpos, albedo, normal, specular, toCam);
    }
    return float4(col, 1.0f);
}