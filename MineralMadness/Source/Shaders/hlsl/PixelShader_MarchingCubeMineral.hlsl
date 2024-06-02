#include "Headers/Math.hlsli"

struct v2p
{
	float4 hPos : SV_Position;
	float4 vPos : VIEW_POSITION;
	float4 wPos : WORLD_POSITION;
	float3 vNormal : NORMAL;
	float3 wNormal : WORLD_NORMAL;
};

Texture2D tex_crystalMap : register(t0); // crystal normal map
SamplerState smp : register(s0);

struct DeferredViews
{
	float4 wposition : SV_TARGET0; // WORLD POSITION
	float4 wnormal : SV_TARGET1; // WORLD NORMAL
};

DeferredViews main(v2p ip) : SV_TARGET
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
	float3 bumpedWorldNormal = normalMapping(fragWorldNormal, blendedBump);

	DeferredViews views;
	views.wposition = float4(fragWorldPos.xyz, 1.f);
	views.wnormal = float4(bumpedWorldNormal.xyz, 1.f);
	return views;
}