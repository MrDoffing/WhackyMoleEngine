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
	float3 color;
	float intensity;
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

/* Deferred Textures
* [0] Albedo, [1] Normal, [2] Roughness, [3] Metallicness, [4] Emission, [5] ViewPosition, [6] Refraction, [7] Reflections
*/
Texture2D tex_maps[8] : register(t0);
SamplerState smp;

#define PI 3.14159265359f
#define HalfPI 1.570796327f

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
	float convertedLightIntensity = pow(intensity, 0.25f) * 3.1953f; // converts light intensity to approximate brightness of attenuation func 1/x^2.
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
float3 lighting_PBR(PointLight light, float3 position, float3 normal, float3 albedo, float roughness, float metallicness, float3 reflectionColor) {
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

	//return fresnelSchlick(saturate(dot(normal, viewVec)), surfaceReflectionAtZeroIncidence(float3(0,0,0), metallicness));
	//return pow(saturate(dot(reflect(-viewVec, normal), lightVec)), 99);
	//return radiance * NdotL * F / denominator;

	float3 outgoingRadiance = (kD * albedo / PI + specular) * radiance * NdotL;
	return outgoingRadiance;
}

float4 main(v2p ip) : SV_TARGET
{
	float2 uv = ip.hPos.xy / cb_size.xy;

	// deferred maps
	float3 albedo = tex_maps[0].Sample(smp, uv).xyz;
	float3 vnormal = tex_maps[1].Sample(smp, uv).xyz; // view space
	float roughness = tex_maps[2].Sample(smp, uv).x;
	float metallicness = tex_maps[3].Sample(smp, uv).x;
	//float4 emission = tex_maps[4].Sample(smp, uv); // unused
	float3 vpos = tex_maps[5].Sample(smp, uv).xyz; // view space
	//float refraction = tex_maps[6].Sample(smp, uv).x; // unused
	float3 reflectionUVF = tex_maps[7].Sample(smp, uv).xyz; // (U, V, Fade), uv coords and fade factor.
	float3 reflectionColor = float3(1,1,1);
	if(reflectionUVF.z > 0.0001f)
		reflectionColor = tex_maps[0].Sample(smp, reflectionUVF.xy).xyz * reflectionUVF.z; // albedo reflection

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
			col += lighting_PBR(cb_lights[i], vpos, vnormal, albedo, roughness, metallicness, reflectionColor);
	}
	col *= exp(-length(vpos.xyz) * cb_vls_absorbptionCoefficient_toEye);
	return float4(col, 1.0f);
}