struct v2p
{
    float4 hPos : SV_POSITION;
    float2 uv : TEXCOORD;
};

cbuffer ClientSize : register(b0)
{
    float4 cb_size;
};

#define SPOTLIGHTBATCH_COUNT 64
struct Spotlight
{
    float3 position;
    float radius;
    float3 direction;
    float angle;
    float3 diffuseColor;
    float falloffPower;
    float3 specularColor;
    int useTexture;
    float4x4 viewMat;
};
cbuffer LightData : register(b2)
{
    int cb_lightCount;
    float3 cb_padding;
    Spotlight cb_lights[SPOTLIGHTBATCH_COUNT];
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

Texture2D tex_maps[5] : register(t0);
Texture2D tex_cookie : register(t10);
SamplerState smp : register(s0);

#define HalfPI 1.570796327f

float3 lighting(Spotlight light, float3 pos, float3 albedo, float3 normal, float4 specularReflectionAndIntensity, float3 toCam)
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
    float3 vnormal = tex_maps[1].Sample(smp, uv).xyz;
    float4 specular = tex_maps[2].Sample(smp, uv);
    //float4 emission = tex_maps[3].Sample(smp, uv);
    float3 vpos = tex_maps[4].Sample(smp, uv).xyz;
    //float refraction = tex_maps[4].Sample(smp, uv).x; // not used currently

    float3 toCam = normalize(-vpos.xyz);

    float3 col = float3(0, 0, 0);
    for (int i = 0; i < cb_lightCount; i++)
    {
        Spotlight light = cb_lights[i];
        float3 toLight = light.position - vpos;
        float distanceToLight = length(toLight);
        toLight /= distanceToLight;
        float angle = acos(dot(-toLight, light.direction));
        if (distanceToLight < light.radius && angle < light.angle) // skip light calculation if outside bounding sphere or if angle is greater than threshold
        {
            float3 lightViewPos = mul(float4(vpos, 1), light.viewMat).xyz; // view position
            float2 cookieUV = lightViewPos.xy / lightViewPos.z; // normalize view position (depth = 1)
            cookieUV /= tan(light.angle); // map [-radius, radius] -> [-1, 1]
            cookieUV = cookieUV * 0.5f + 0.5f; // map [-1, 1] -> [0, 1]
            cookieUV.y = 1 - cookieUV.y; // flip Y
            float cookieFactor = tex_cookie.Sample(smp, cookieUV).x;
                
            float falloffFactor = 1 - pow(abs(angle / light.angle), light.falloffPower); // smooth light
            col += lighting(light, vpos, albedo, vnormal, specular, toCam) * falloffFactor * cookieFactor;
        }
    }
    col *= exp(-length(vpos.xyz) * cb_vls_absorbptionCoefficient_toEye);
    return float4(col, 1);
}