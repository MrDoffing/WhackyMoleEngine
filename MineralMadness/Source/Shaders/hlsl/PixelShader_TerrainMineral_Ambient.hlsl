#include "Headers/TerrainMineral.hlsli"

struct v2p
{
	float4 hPos : SV_POSITION;
	float2 uv : TEXCOORD;
};

cbuffer screenSize : register(b0)
{
	float4 cb_screenSizes;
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
cbuffer AmbientBuffer : register(b6)
{
	float4 cb_ambient; // xyz color, w factor
}

Texture2D tex_worldPosition : register(t0);
Texture2D tex_worldNormal : register(t1);
Texture2D tex_ambientOcclusion : register(t2);
SamplerState smp : register(s0);

float4 main(v2p ip) : SV_TARGET
{
	float2 uv = ip.uv;
	float3 fragWorldPos = tex_worldPosition.Sample(smp, uv).xyz;
	float3 fragWorldNormal = tex_worldNormal.Sample(smp, uv).xyz;
	float ambientOcclusion = tex_ambientOcclusion.Sample(smp, uv).x;

	float3 color = float3(0, 0, 0);
	int steps = cb_terrainMineralProperties.sampleSteps;
	float stepDist = 1.f / steps;
	float acc = 0.f;
	float distToFrag = length(fragWorldPos.xyz - cb_camera.position.xyz);
	float3 toWorldFrag = normalize(fragWorldPos.xyz - cb_camera.position.xyz);
	float preVal = 0.f;
	for (int i = 0; i < steps; i++) {
		float3 samplePos = fragWorldPos + toWorldFrag * stepDist * i;
		float val = sampleVoronoi(samplePos, cb_terrainMineralProperties);
		if (i != 0) {
			float area = (preVal + (val - preVal) * 0.5f) * stepDist;
			acc += area;
		}
		preVal = val;
	}

	float3 ambientFactor = cb_ambient.rgb * cb_ambient.w;
	float3 mineralColor = cb_terrainMineralProperties.color;
	float3 surfaceColor = mineralColor * ambientFactor * ambientOcclusion;
	float3 depthColor = mineralColor * ambientFactor * acc * cb_terrainMineralProperties.depthRadiance;

	float viewAngleDot = saturate(dot(fragWorldNormal, -toWorldFrag));
	color = lerp(surfaceColor, depthColor, viewAngleDot);

	color *= exp(-distToFrag * cb_vls.absorbptionCoefficient_toEye);

	return float4(color, 1.0f);
}