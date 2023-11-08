struct v2p
{
	float4 hPos : SV_POSITION;
	float2 uv : TEXCOORD;
};

cbuffer ScreenSize : register(b0)
{
	float4 cb_screenSize;
}

cbuffer ProjectionProperties : register(b1)
{
	float4 cb_frustom_origin;
	float4 cb_frustom_topLeft;
	float4 cb_frustom_topRight;
	float4 cb_frustom_bottomRight;
	float4 cb_frustom_bottomLeft;
}

Texture2D tex_vpos : register(t0);
SamplerState smp;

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

float mod(float x, float m) {
	x /= m;
	return (x - floor(x)) * m;
}

bool onGridLine(float2 gridPos, float gridStep, float lineThickness) {
	float2 rest = float2(mod(gridPos.x, gridStep), mod(gridPos.y, gridStep));
	float2 toCenter = float2(gridStep / 2 - abs(gridStep / 2 - rest.x), gridStep / 2 - abs(gridStep / 2 - rest.y));
	if (toCenter.x < lineThickness || toCenter.y < lineThickness) {
		return true;
	}
	return false;
}
bool onGridSystem(float2 gridPos) {
	if (onGridLine(gridPos, 1.f, 0.01f)) {
		return true;
	}
	if (onGridLine(gridPos, 0.2f, 0.0025f)) {
		return true;
	}
	return false;
}

float4 raycastGrid(float3 rayPosition, float3 rayDirection, float backgroundDepth) {
	float4 color = float4(0, 0, 0, 0);
	// grid lines
	float3 gridLineColor = float3(1, 1, 1) * 0.0f;
	if (rayDirection.y != 0) {
		float distToPlaneIntersection = -rayPosition.y / rayDirection.y;
		if (distToPlaneIntersection > 0) {
			float3 intersectPos = rayPosition + rayDirection * distToPlaneIntersection;
			float texelGridDepth = length(rayPosition-intersectPos);
			bool visible = (backgroundDepth < 0.000001f || texelGridDepth < backgroundDepth);
			if (visible && onGridSystem(intersectPos.xz)) {
				//color = lerp(color, gridLineColor, 1 - pow(1 - abs(dot(normalize(rayPosition - intersectPos), float3(0, 1, 0))), 1.f));
				color.xyz = gridLineColor;
				color.w = abs(dot(normalize(rayPosition - intersectPos), float3(0, 1, 0)));
			}
		}
	}
	return color;
}

float4 main(v2p ip) : SV_TARGET
{
	float2 uv = ip.uv;
	float2 uvTexelStep = 0.25f * float2(1, 1) / cb_screenSize.xy;

	float3 vpos = tex_vpos.Sample(smp, uv).xyz;
	float depth = length(vpos.xyz);
	//return float4(vpos, 1.f);

	float4 color = float4(0, 0, 0, 0);
	color += raycastGrid(cb_frustom_origin.xyz, interpolateFrustumCorners(uv + float2(1, 0) * uvTexelStep), depth);
	color += raycastGrid(cb_frustom_origin.xyz, interpolateFrustumCorners(uv + float2(-1, 0) * uvTexelStep), depth);
	color += raycastGrid(cb_frustom_origin.xyz, interpolateFrustumCorners(uv + float2(0, 1) * uvTexelStep), depth);
	color += raycastGrid(cb_frustom_origin.xyz, interpolateFrustumCorners(uv + float2(0, -1) * uvTexelStep), depth);
	color /= 4.f;

	return color;
}