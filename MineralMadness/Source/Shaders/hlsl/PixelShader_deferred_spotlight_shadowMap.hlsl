struct v2p
{
    float4 hPos : SV_POSITION;
    float2 uv : TEXCOORD;
};

cbuffer ClientSize : register(b0)
{
    float4 cb_size;
};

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
    Spotlight cb_light;
}
cbuffer camBuffer : register(b3)
{
    float4x4 cb_viewMatrix; // in world space (cannot use in this shader)
    float4x4 cb_projMatrix;
    float4x4 cb_viewProjMatrix;
};
cbuffer ProjectionProperties : register(b4)
{
    float cb_fieldOfView;
    float cb_aspectRatio;
    float cb_nearPlane;
    float cb_farPlane;
};
cbuffer VolymetricLightSettings : register(b5)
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
Texture2D tex_shadow : register(t11);
SamplerState smp : register(s0);

#define HalfPI 1.570796327f
#define SHADOW_BIAS 0.01f

float linearizeDepth(float depth)
{
    float n = cb_nearPlane; // camera z near
    float f = cb_farPlane; // camera z far    
    return (f * n) / (f + depth * (n - f));
}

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
    
    Spotlight light = cb_light;
    float3 toLight = light.position - vpos;
    float distanceToLight = length(toLight);
    toLight /= distanceToLight;
    float angle = acos(dot(-toLight, light.direction));
    if (distanceToLight < light.radius && angle < light.angle) // skip light calculation if outside bounding sphere or if angle is greater than threshold
    {
        float3 lightViewPos = mul(float4(vpos, 1), light.viewMat).xyz; // view position
        float4 shadowMapPosH = mul(float4(lightViewPos, 1.f), cb_projMatrix);
        shadowMapPosH.xyz /= shadowMapPosH.w;
        float2 shadowMapUV = shadowMapPosH.xy * 0.5f + float2(1, 1) * 0.5f;
        shadowMapUV.y = 1 - shadowMapUV.y; // flip Y uv
        float pixelDepth = lightViewPos.z;
        float shadowMapDepth = linearizeDepth(tex_shadow.Sample(smp, shadowMapUV).x) + SHADOW_BIAS;
        float shadowColorFactor = pixelDepth < shadowMapDepth;
                
        float falloffFactor = 1 - pow(abs(angle / light.angle), light.falloffPower); // smooth light
        col += lighting(light, vpos, albedo, vnormal, specular, toCam) * falloffFactor * shadowColorFactor;
    }
    col *= exp(-length(vpos.xyz) * cb_vls_absorbptionCoefficient_toEye);
    return float4(col, 1);
}