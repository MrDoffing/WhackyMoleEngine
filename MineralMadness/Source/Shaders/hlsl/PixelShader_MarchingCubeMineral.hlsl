struct v2p
{
	float4 hPos : SV_Position;
	float4 vPos : VIEW_POSITION;
	float4 wPos : WORLD_POSITION;
	float3 vNormal : NORMAL;
	float3 wNormal : WORLD_NORMAL;
};

cbuffer CameraProperties : register(b0)
{
	float4 cb_cam_position;
	float4 cb_cam_forward;
	float4 cb_cam_up;
	float4 cb_cam_right;
}
cbuffer ProjectionProperties : register(b4)
{
	float cb_fieldOfView;
	float cb_aspectRatio;
	float cb_nearPlane;
	float cb_farPlane;
};

Texture2D tex_crystalMap : register(t0); // crystal normal map
SamplerState smp : register(s0);

float3 normalMapping(float3 normal, float3 mappedNormal)
{
	// create change of basis matrix to transform the normal
	float3 tangent = normalize(mappedNormal - normal * dot(mappedNormal, normal));
	float3 bitangent = cross(normal, tangent);
	float3x3 tbn = float3x3(tangent, bitangent, normal);
	return mul(mappedNormal, tbn);
}

float4 main(v2p ip) : SV_TARGET
{
	float3 fragViewPos = ip.vPos.xyz;
	float3 fragWorldPos = ip.wPos.xyz;
	float3 fragViewNormal = ip.vNormal;
	float3 fragWorldNormal = ip.wNormal;

	float2 uvXAxis = float2(fragWorldPos.z % 1.f, fragWorldPos.y % 1.f);
	float2 uvYAxis = float2(fragWorldPos.x % 1.f, fragWorldPos.z % 1.f);
	float2 uvZAxis = float2(fragWorldPos.x % 1.f, fragWorldPos.y % 1.f);
	float3 uvBumpXAxis = tex_crystalMap.Sample(smp, uvXAxis).xyz * 2 - 0.5; // Sample from normal map
	float3 uvBumpYAxis = tex_crystalMap.Sample(smp, uvYAxis).xyz * 2 - 0.5; // Sample from normal map
	float3 uvBumpZAxis = tex_crystalMap.Sample(smp, uvZAxis).xyz * 2 - 0.5; // Sample from normal map
	float dotXAxis = abs(dot(fragWorldNormal, float3(1, 0, 0)));
	float dotYAxis = abs(dot(fragWorldNormal, float3(0, 1, 0)));
	float dotZAxis = abs(dot(fragWorldNormal, float3(0, 0, 1)));
	float3 blendedBump = normalize(uvBumpXAxis * dotXAxis + uvBumpYAxis * dotYAxis + uvBumpZAxis * dotZAxis);
	
	fragViewNormal = normalMapping(fragViewNormal, normalize(blendedBump));

	float3 toEye = normalize(-fragViewPos);
	float frontDot = saturate(dot(toEye, fragViewNormal));
	float3 frontColor = float3(0.f, 0.f, 1.f);
	//float3 frontColor = float3(1.f, 0.f, 0.f);
	float3 sideColor = float3(0.5f, 0.5f, 1.f);
	float3 color = lerp(sideColor, frontColor, frontDot);
	//color = blendedBump;

	//color *= exp(-length(fragViewPos) * cb_vls_absorbptionCoefficient_toEye);
	color *= exp(-length(fragViewPos) * 0.2f);

	return float4(color, 1.0f);
}