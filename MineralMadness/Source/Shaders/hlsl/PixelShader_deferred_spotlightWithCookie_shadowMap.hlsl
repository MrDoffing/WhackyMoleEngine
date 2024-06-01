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
    float3 color;
    float falloffPower;
    float4x4 viewMat;
    float intensity;
    float3 padding;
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

/* Deferred Textures
* [0] Albedo, [1] Normal, [2] Roughness, [3] Metallicness, [4] Emission, [5] ViewPosition, [6] Refraction
*/
Texture2D tex_maps[7] : register(t0);
Texture2D tex_cookie : register(t10);
Texture2D tex_shadow : register(t11);
SamplerState smp : register(s0);

#define PI 3.14159265359f
#define HalfPI 1.570796327f
#define SHADOW_BIAS 0.01f

// Attentuation is an optimization of the attenuation func (1/x^2). Has limited range and brightness. Generally lower brightness.
// Note: Radius of light depends on light's intensity.
float3 lightRadiance_limitedSquared(float distanceToLight, float intensity, float3 color) {
    // Note: variable 'convertedLightIntensity' is also the range of the light.
    float convertedLightIntensity = pow(abs(intensity), 0.25f) * 3.1953f; // converts light intensity to approximate brightness of attenuation func 1/x^2.
    float attenuation = (1.0f - sqrt(sin(saturate(distanceToLight / convertedLightIntensity) * HalfPI))) * convertedLightIntensity; // linear limited attenuation, needs to be squared.
    float squaredAttenuation = attenuation * attenuation;
    float3 radiance = color * squaredAttenuation;
    return radiance;
}

float dynamicBias(float3 texelNormal, float3 lightNormal, float lightViewZ)
{
    float bias = tan(abs(dot(texelNormal, lightNormal))) * 0.5f;
    int shadowWidth, shadowHeight;
    tex_shadow.GetDimensions(shadowWidth, shadowHeight);
    float camWidth = tan(cb_fieldOfView / 2.f) * 2 * cb_aspectRatio * lightViewZ;
    bias *= camWidth / shadowWidth;
    return bias;
}

float linearizeDepth(float depth)
{
    float n = cb_nearPlane; // camera z near
    float f = cb_farPlane; // camera z far    
    return (f * n) / (f + depth * (n - f));
}

float3 surfaceReflectionAtZeroIncidence(float3 albedo, float metallicness) {
    float3 F0 = float3(1, 1, 1) * 0.04f;
    return lerp(F0, albedo, float3(1, 1, 1) * metallicness);
}
float3 fresnelSchlick(float cosTheta, float3 F0)
{
    return F0 + (1.0f - F0) * pow(saturate(1.0f - cosTheta), 5.0f);
}
// Normal distribution function
float DistributionGGX(float3 normal, float3 halfwayVec, float roughness)
{
    float a = roughness * roughness;
    float a2 = a * a;
    float NdotH = max(dot(normal, halfwayVec), 0.0f);
    float NdotH2 = NdotH * NdotH;

    float num = a2;
    float denom = (NdotH2 * (a2 - 1.0f) + 1.0f);
    denom = PI * denom * denom;

    return num / denom;
}

float GeometrySchlickGGX(float NdotV, float roughness)
{
    float r = (roughness + 1.0f);
    float k = (r * r) / 8.0f;

    float num = NdotV;
    float denom = NdotV * (1.0f - k) + k;

    return num / denom;
}
// Geometry function
float GeometrySmith(float3 normal, float3 viewVec, float3 lightVec, float roughness)
{
    float NdotV = max(dot(normal, viewVec), 0.0f);
    float NdotL = max(dot(normal, lightVec), 0.0f);
    float ggx2 = GeometrySchlickGGX(NdotV, roughness);
    float ggx1 = GeometrySchlickGGX(NdotL, roughness);
    return ggx1 * ggx2;
}
float3 lighting_PBR(Spotlight light, float3 position, float3 normal, float3 albedo, float roughness, float metallicness) {
    float3 cameraPosition = float3(0, 0, 0);
    float3 lightVec = normalize(light.position.xyz - position); // L, wi (light vector)
    float3 viewVec = normalize(cameraPosition - position); // V, w0 (view vector) // <--- optimize out
    float3 halfwayVec = normalize(viewVec + lightVec); // H (halfway vector)
    float NdotL = max(dot(normal, lightVec), 0.0);
    float NdotV = max(dot(normal, viewVec), 0.0); // <--- optimize out
    float HdotV = max(dot(halfwayVec, viewVec), 0.0);

    // light radiance
    float angleToLight = acos(dot(-lightVec, light.direction));
    float falloffFactor = 1 - pow(abs(angleToLight / light.angle), light.falloffPower); // smooth light
    float distanceToLight = length(light.position.xyz - position);
    float3 radiance = lightRadiance_limitedSquared(distanceToLight, light.intensity, light.color) * falloffFactor;

    // cook-torrance brdf
    float NDF = DistributionGGX(normal, halfwayVec, roughness);
    float G = GeometrySmith(normal, viewVec, lightVec, roughness);
    float3 F0 = surfaceReflectionAtZeroIncidence(albedo, metallicness); // <--- optimize out
    float3 F = fresnelSchlick(HdotV, F0);

    float3 kS = F;
    float3 kD = float3(1, 1, 1) - kS;
    kD *= 1.0f - metallicness;

    float3 numerator = NDF * G * F;
    float denominator = 4.0f * NdotV * NdotL + 0.0001f;
    float3 specular = numerator / denominator;

    float3 outgoingRadiance = (kD * albedo / PI + specular) * radiance * NdotL;
    return outgoingRadiance;
}

float4 main(v2p ip) : SV_TARGET
{
    float2 uv = ip.hPos.xy / cb_size.xy;
	// deferred maps
    float3 albedo = tex_maps[0].Sample(smp, uv).xyz;
    float3 vnormal = tex_maps[1].Sample(smp, uv).xyz;
    float roughness = tex_maps[2].Sample(smp, uv).x;
    float metallicness = tex_maps[3].Sample(smp, uv).x;
    //float4 emission = tex_maps[4].Sample(smp, uv);
    float3 vpos = tex_maps[5].Sample(smp, uv).xyz;
    //float refraction = tex_maps[6].Sample(smp, uv).x; // not used currently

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
        /* SOFT SHADOW (need very high bias!) */ 
        //float2 shadowSize;
        //tex_shadow.GetDimensions(shadowSize.x, shadowSize.y);
        //float2 uvFrac = frac(shadowMapUV * shadowSize);
        //float2 shadowStep = float2(1, 1) / shadowSize;
        //float shadowMapDepthTop = linearizeDepth(tex_shadow.Sample(smp, shadowMapUV + float2(0, 1) * shadowStep).x) + SHADOW_BIAS;
        //float shadowMapDepthRight = linearizeDepth(tex_shadow.Sample(smp, shadowMapUV + float2(1, 0) * shadowStep).x) + SHADOW_BIAS;
        //float shadowMapDepthTopRight = linearizeDepth(tex_shadow.Sample(smp, shadowMapUV + float2(1, 1) * shadowStep).x) + SHADOW_BIAS;
        //float shadowCenter = pixelDepth < shadowMapDepth;
        //float shadowTop = pixelDepth < shadowMapDepthTop;
        //float shadowRight = pixelDepth < shadowMapDepthRight;
        //float shadowTopRight = pixelDepth < shadowMapDepthTopRight;
        //float softX1 = lerp(shadowCenter, shadowRight, uvFrac.x);
        //float softX2 = lerp(shadowTop, shadowTopRight, uvFrac.x);
        //float soft = lerp(softX1, softX2, uvFrac.y);
        //soft = 0.5f - cos(soft * 3.1415f) * 0.5f;
        float soft = pixelDepth < shadowMapDepth;
        
        float2 cookieUV = lightViewPos.xy / lightViewPos.z; // normalize view position (depth = 1)
        cookieUV /= tan(light.angle); // map [-radius, radius] -> [-1, 1]
        cookieUV = cookieUV * 0.5f + 0.5f; // map [-1, 1] -> [0, 1]
        cookieUV.y = 1 - cookieUV.y; // flip Y
        float cookieFactor = tex_cookie.Sample(smp, cookieUV).x;
                
        col += lighting_PBR(light, vpos, vnormal, albedo, roughness, metallicness) * cookieFactor * soft;
    }
    col *= exp(-length(vpos.xyz) * cb_vls_absorbptionCoefficient_toEye);
    return float4(col, 1);
}