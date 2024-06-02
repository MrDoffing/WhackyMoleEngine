#include "Headers/Math.hlsli"
#include "Headers/TerrainMineral.hlsli"

struct v2p
{
	float4 hPos : SV_Position;
	float4 vPos : VIEW_POSITION;
	float4 wPos : WORLD_POSITION;
	float3 vNormal : NORMAL;
	float3 wNormal : WORLD_NORMAL;
};

cbuffer TerrainMineralProperties : register(b5)
{
	TerrainMineralProperties cb_terrainMineralProperties;
}

Texture2D tex_crystalMap : register(t0); // crystal normal map
SamplerState smp : register(s0);

struct DeferredViews
{
	float4 albedo : SV_TARGET0;
	float4 vnormal : SV_TARGET1;
	float roughness : SV_TARGET2;
	float metallicness : SV_TARGET3;
	float4 emission : SV_TARGET4;
	float4 vposition : SV_TARGET5;
};

DeferredViews main(v2p ip)
{
	float3 fragWorldPos = ip.wPos.xyz;
	float3 fragWorldNormal = ip.wNormal;

	float2 uvXAxis = float2(fragWorldPos.z % 1.f, fragWorldPos.y % 1.f);
	float2 uvYAxis = float2(fragWorldPos.x % 1.f, fragWorldPos.z % 1.f);
	float2 uvZAxis = float2(fragWorldPos.x % 1.f, fragWorldPos.y % 1.f);
	float3 uvBumpXAxis = tex_crystalMap.Sample(smp, uvXAxis).xyz * 2.f - 1.0f; // Sample from normal map
	float3 uvBumpYAxis = tex_crystalMap.Sample(smp, uvYAxis).xyz * 2.f - 1.0f; // Sample from normal map
	float3 uvBumpZAxis = tex_crystalMap.Sample(smp, uvZAxis).xyz * 2.f - 1.0f; // Sample from normal map
	float dotXAxis = abs(dot(fragWorldNormal, float3(1, 0, 0)));
	float dotYAxis = abs(dot(fragWorldNormal, float3(0, 1, 0)));
	float dotZAxis = abs(dot(fragWorldNormal, float3(0, 0, 1)));
	float3 blendedBump = normalize(uvBumpXAxis * dotXAxis + uvBumpYAxis * dotYAxis + uvBumpZAxis * dotZAxis);

	DeferredViews views;
	float3 color = cb_terrainMineralProperties.color;
	views.albedo = float4(color, 1.f);
	views.vnormal = float4(normalMapping(ip.vNormal, blendedBump), 1.f);
	views.roughness = 1.f;
	views.metallicness = 0.f;
	views.emission = 0.f;
	views.vposition = ip.vPos;

	return views;
}