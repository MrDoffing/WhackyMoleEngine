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

/* Deferred Textures
* [0] Albedo, [1] Normal, [2] Roughness, [3] Metallicness, [4] Emission, [5] ViewPosition, [6] Refraction, [7] Reflections
*/
Texture2D tex_maps[8] : register(t0);
SamplerState smp;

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
			col += lighting_PBR_pointLight(cb_lights[i], vpos, vnormal, albedo, roughness, metallicness);
	}
	col *= exp(-length(vpos.xyz) * cb_vls.absorbptionCoefficient_toEye);
	return float4(col, 1.0f);
}