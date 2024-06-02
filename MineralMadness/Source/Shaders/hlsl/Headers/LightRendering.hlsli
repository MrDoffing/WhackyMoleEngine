#include "Common.hlsli"
#include "Math.hlsli"

#ifndef __LIGHT_RENDERING_HLSLI__
#define __LIGHT_RENDERING_HLSLI__

struct PointLight
{
	float3 position;
	float radius;
	float3 color;
	float intensity;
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

// Realistic light attenuation. Problem with this is that it has infinite brightness at close ranges and reaches infinitely long ranges.
float3 lightRadiance_simplistic(float distanceToLight, float intensity, float3 color) {
	float attenuation = 1.f / distanceToLight;
	float3 radiance = color * attenuation * intensity;
	return radiance;
}
float3 lightRadiance_squaredDistance(float distanceToLight, float intensity, float3 color) {
	float attenuation = 1.f / (distanceToLight * distanceToLight);
	float3 radiance = color * attenuation * intensity;
	return radiance;
}
// Attentuation is an optimization of the attenuation func (1/x). Has limited range and brightness. Generally lower brightness.
// Note: Radius of light depends on light's intensity.
float3 lightRadiance_limited(float distanceToLight, float intensity, float3 color) {
	// Note: variable 'convertedLightIntensity' is also the range of the light.
	float convertedLightIntensity = sqrt(intensity) * 3.2f; // converts light intensity to approximate brightness of attenuation func 1/x.
	float attenuation = 1.0f - sqrt(sin(saturate(distanceToLight / convertedLightIntensity) * HalfPI));
	float3 radiance = color * attenuation * convertedLightIntensity;
	return radiance;
}
float3 lightRadiance_limitedSquared(float distanceToLight, float intensity, float3 color) {
	// Note: variable 'convertedLightIntensity' is also the range of the light.
	float convertedLightIntensity = pow(abs(intensity), 0.25f) * 3.1953f; // converts light intensity to approximate brightness of attenuation func 1/x^2.
	float attenuation = (1.0f - sqrt(sin(saturate(distanceToLight / convertedLightIntensity) * HalfPI))) * convertedLightIntensity; // linear limited attenuation, needs to be squared.
	float squaredAttenuation = attenuation * attenuation;
	float3 radiance = color * squaredAttenuation;
	return radiance;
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

float3 lighting_PBR_pointLight(PointLight light, float3 position, float3 normal, float3 albedo, float roughness, float metallicness) {
	float3 cameraPosition = float3(0, 0, 0);
	float3 lightVec = normalize(light.position.xyz - position); // L, wi (light vector)
	float3 viewVec = normalize(cameraPosition - position); // V, w0 (view vector) // <--- optimize out
	float3 halfwayVec = normalize(viewVec + lightVec); // H (halfway vector)
	float NdotL = max(dot(normal, lightVec), 0.0);
	float NdotV = max(dot(normal, viewVec), 0.0); // <--- optimize out
	float HdotV = max(dot(halfwayVec, viewVec), 0.0);

	// light radiance
	float distanceToLight = length(light.position.xyz - position);
	float3 radiance = lightRadiance_limitedSquared(distanceToLight, light.intensity, light.color);

	// cook-torrance brdf
	float NDF = DistributionGGX(normal, halfwayVec, roughness);
	float G = GeometrySmith(normal, viewVec, lightVec, roughness);
	float3 F0 = surfaceReflectionAtZeroIncidence(albedo, metallicness); // <--- optimize out
	float3 F = fresnelSchlick(HdotV, F0);
	float3 F2 = fresnelSchlick(saturate(dot(normal, viewVec)), F0);

	float3 kS = F;
	float3 kD = float3(1, 1, 1) * 1.f - kS;
	kD *= 1.0f - metallicness;

	float3 numerator = NDF * G * F;
	float denominator = 4.0f * NdotV * NdotL + 0.0001f;
	float3 specular = numerator / denominator;

	float3 outgoingRadiance = (kD * albedo / PI + specular) * radiance * NdotL;
	return outgoingRadiance;
}

float3 lighting_PBR_spotlight(Spotlight light, float3 position, float3 normal, float3 albedo, float roughness, float metallicness) {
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

#endif // __LIGHT_RENDERING_HLSLI__