struct v2p
{
	float4 hPos : SV_POSITION;
	float2 uv : TEXCOORD;
};

cbuffer ProjectionProperties : register(b1)
{
	float4 cb_frustom_origin;
	float4 cb_frustom_topLeft;
	float4 cb_frustom_topRight;
	float4 cb_frustom_bottomRight;
	float4 cb_frustom_bottomLeft;
}

float3 interpolateFrustumCorners(float2 uv) {
	float3 origin = cb_frustom_origin.xyz;
	float3 topLeft = cb_frustom_topLeft.xyz - origin;
	float3 topRight = cb_frustom_topRight.xyz - origin;
	float3 bottomLeft = cb_frustom_bottomLeft.xyz - origin;
	float3 bottomRight = cb_frustom_bottomRight.xyz - origin;
	float3 topLerp = lerp(topLeft, topRight, uv.x);
	float3 bottomLerp = lerp(bottomLeft, bottomRight, uv.x);
	float3 middleLerp = lerp(topLerp, bottomLerp, uv.y);
	return normalize(middleLerp);
}

float3 pickSkyboxColor(float3 rayPosition, float3 rayDirection) {
	float3 color = float3(0, 0, 0);
	// sky
	float3 skyHorizonColor = float3(0.8f, 0.8f, 0.9f);
	float3 skyTopColor = float3(0.6f, 0.6f, 0.95f);
	float dotToSky = dot(rayDirection, float3(0, 1, 0));
	float3 skyColor = lerp(skyHorizonColor, skyTopColor, smoothstep(0, 0.5f, dotToSky));
	float3 bottomColor = float3(1, 1, 1) * 0.3f;
	color = lerp(bottomColor, skyColor, smoothstep(-0.01, 0, dotToSky));
	return color;
}

float4 main(v2p ip) : SV_TARGET
{
	float2 uv = ip.uv;

	float3 color = pickSkyboxColor(cb_frustom_origin.xyz, interpolateFrustumCorners(uv));

	return float4(color, 1.f);
}