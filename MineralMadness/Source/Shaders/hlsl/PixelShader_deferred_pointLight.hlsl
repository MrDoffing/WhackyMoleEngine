struct v2p
{
    float4 hPos : SV_POSITION;
    float2 uv : TEXCOORD;
};

cbuffer ClientSize : register(b0)
{
    float4 cb_size;
};

#define LIGHT_COUNT 32
struct PointLight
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
    PointLight cb_lights[LIGHT_COUNT];
}

cbuffer SSAOKernels : register(b3)
{
    float3 kernels[16];
}

Texture2D tex_maps[6] : register(t0);
SamplerState smp;

#define HalfPI 1.570796327f

float3 lighting(PointLight light, float3 pos, float3 albedo, float3 normal, float4 specularReflectionAndIntensity, float3 toCam)
{
    float3 toLight = light.position - pos;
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
        specularFactor = pow(specularFactor, specularReflectionAndIntensity.w * 256); // Clamp
    }
    
    // lighting (diffuse and specular)
    float3 col = float3(0, 0, 0);
    col += albedo * diffuseColor * diffuseFactor; // diffuse
    col += specularColor * specularReflectionAndIntensity.rgb * specularFactor; //specular
    col *= distanceFactor;
    return col;
}

static float scatteringProp = 0.03f;
static float absorbptionCoefficient = 0.5f;
static float absorbptionCoefficient_light = 8.f;

float4 main(v2p ip) : SV_TARGET
{
    float2 uv = ip.hPos.xy / cb_size.xy;

	// deferred maps
    float3 albedo = tex_maps[0].Sample(smp, uv).xyz;
    float3 vnormal = tex_maps[1].Sample(smp, uv).xyz; // view space
    float4 specular = tex_maps[2].Sample(smp, uv);
    float4 emission = tex_maps[3].Sample(smp, uv);
    float3 vpos = tex_maps[4].Sample(smp, uv).xyz; // view space
    //float refraction = tex_maps[4].Sample(smp, uv).x; // not used currently

    float3 toCam = normalize(-vpos.xyz);
    //albedo *= 2;
    float3 col = float3(0, 0, 0);
    for (int i = 0; i < cb_light_count; i++)
    {
        float distanceToLight = length(vpos - cb_lights[i].position); // check distance to light
        if (distanceToLight < cb_lights[i].radius) // skip light calculation if outside bounding sphere
            col += lighting(cb_lights[i], vpos, albedo, vnormal, specular, toCam);
    }
    col *= exp(-length(vpos) * 0.3f);
    return float4(col, 1.0f);
}