#include "Headers/TerrainMineral.hlsli"
#include "Headers/LightRendering.hlsli"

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
cbuffer LightData : register(b2)
{
	int cb_light_count;
	int3 cb_padding;
	PointLight cb_lights[LIGHT_COUNT];
}
cbuffer VolymetricLightSettings : register(b3)
{
	VolymetricLightSettings cb_vls;
};
cbuffer CameraProperties : register(b4)
{
	CameraProperties cb_camera;
}
cbuffer TerrainMineralProperties : register(b5)
{
	TerrainMineralProperties cb_terrainMineralProperties;
}

///* Deferred Textures
//* [0] Albedo, [1] Normal, [2] Roughness, [3] Metallicness, [4] Emission, [5] ViewPosition, [6] Refraction, [7] Reflections
//*/
//Texture2D tex_maps[8] : register(t0);
Texture2D tex_worldPosition : register(t0);
Texture2D tex_worldNormal : register(t1);
SamplerState smp;

float4 main(v2p ip) : SV_TARGET
{
	float2 uv = ip.hPos.xy / cb_size.xy;

	// deferred maps
	float3 wPos = tex_worldPosition.Sample(smp, uv).xyz;
	float3 wNormal = tex_worldNormal.Sample(smp, uv).xyz;

	float3 albedo = cb_terrainMineralProperties.color;
	float roughness = 0.5f;
	float metallicness = 0.0;

	float distToFrag = length(wPos.xyz - cb_camera.position.xyz);
	float3 toWorldFrag = (wPos.xyz - cb_camera.position.xyz) / distToFrag; // normalize

	float3 surfaceColor = float3(0, 0, 0);
	float3 depthColor = float3(0, 0, 0);
	for (int i = 0; i < cb_light_count; i++)
	{
		// Light Properties
		float3 lightPosition = cb_lights[i].position;
		float lightRadius = cb_lights[i].radius;
		float lightIntensity = cb_lights[i].intensity;
		float3 lightColor = cb_lights[i].color;
		// Distance Check
		float3 viewPosToLight = wPos - lightPosition;
		float squaredDistanceToLight = dot(viewPosToLight, viewPosToLight);
		float squaredLightRadius = lightRadius * lightRadius;
		if (squaredDistanceToLight < squaredLightRadius) // skip light calculation if outside bounding sphere
			surfaceColor += lighting_PBR_pointLight(cb_lights[i], wPos, wNormal, albedo, roughness, metallicness);

		int steps = cb_terrainMineralProperties.sampleSteps;
		float stepDist = 1.f / steps;
		float preVal = 0.f;
		for (int i = 0; i < steps; i++) {
			float3 samplePos = wPos + toWorldFrag * stepDist * i;
			float distToLight = length(samplePos - lightPosition);
			if (distToLight < lightRadius) {
				float val = sampleVoronoi(samplePos, cb_terrainMineralProperties);
				if (i != 0) {
					float area = (preVal + (val - preVal) * 0.5f) * stepDist;
					float3 radiance = lightRadiance_limitedSquared(distToLight, lightIntensity, lightColor);
					depthColor += area * cb_terrainMineralProperties.depthRadiance * radiance * albedo;
				}
				preVal = val;
			}
		}
	}

	float3 color = float3(0, 0, 0);
	float viewAngleDot = saturate(dot(wNormal, -toWorldFrag));
	color = lerp(surfaceColor, depthColor, viewAngleDot);

	color *= exp(-distToFrag * cb_vls.absorbptionCoefficient_toEye);

	return float4(color, 1.0f);
}