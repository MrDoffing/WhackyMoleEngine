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

float4 main(v2p ip) : SV_TARGET
{
    float2 uv = ip.hPos.xy / cb_size.xy;

	// deferred maps
    float3 albedo = tex_maps[0].Sample(smp, uv).xyz;
    float3 vnormal = tex_maps[1].Sample(smp, uv).xyz; // view space
    float4 specular = tex_maps[2].Sample(smp, uv);
    //float4 emission = tex_maps[3].Sample(smp, uv); // unused
    float3 vpos = tex_maps[4].Sample(smp, uv).xyz; // view space
    //float refraction = tex_maps[4].Sample(smp, uv).x; // not used currently

    float3 toCam = normalize(-vpos.xyz);
    float3 col = float3(0, 0, 0);
    for (int i = 0; i < cb_light_count; i++)
    {
        // Light Properties
        float3 lightPosition = cb_lights[i].position;
        float lightRadius = cb_lights[i].radius;
        // Distance Check
        float3 viewPosToLight = vpos - lightPosition;
        float squaredDistanceToLight = dot(viewPosToLight, viewPosToLight);
        float squaredLightRadius = lightRadius * lightRadius;
        if (squaredDistanceToLight < squaredLightRadius) // skip light calculation if outside bounding sphere
            col += lighting(cb_lights[i], vpos, albedo, vnormal, specular, toCam); // add light
    }
    col *= exp(-length(vpos.xyz) * cb_vls_absorbptionCoefficient_toEye);
    return float4(col, 1.0f);
}