struct v2p
{
	float4 hPos : SV_POSITION;
	float2 uv : TEXCOORD;
};

cbuffer ClientSize : register(b0)
{
	float4 cb_size;
};
cbuffer camBuffer : register(b1)
{
	float4x4 cb_viewMatrix;
	float4x4 cb_projMatrix;
	float4x4 cb_viewProjMatrix;
};
cbuffer ProjectionProperties : register(b2)
{
	float cb_fieldOfView;
	float cb_aspectRatio;
	float cb_nearPlane;
	float cb_farPlane;
};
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

Texture2D tex_roughness : register(t0);
Texture2D tex_metallicness : register(t1);
Texture2D tex_normal : register(t2);
Texture2D tex_vpos : register(t3);
Texture2D tex_summarize : register(t4);
SamplerState smp;

// Linearize depth from camera
float linearizeDepth(float depth)
{
	float n = cb_nearPlane; // camera z near
	float f = cb_farPlane; // camera z far    
	return (f * n) / (f + depth * (n - f));
}

float3 V2H(float3 viewPos) {
	float4 posH = mul(float4(viewPos, 1.f), cb_projMatrix);
	posH /= posH.w;
	return posH.xyz;
}
float2 H2UV(float3 hPos) {
	float2 uv = hPos.xy * 0.5f + float2(1, 1) * 0.5f;
	uv.y = 1 - uv.y; // flip Y uv
	return uv;
}
float2 V2UV(float3 viewPos) {
	return H2UV(V2H(viewPos));
}

bool isBehindBackground(float3 viewPos, out float3 hPosOut)
{
	float4 posH = mul(float4(viewPos, 1.f), cb_projMatrix);
	posH /= posH.w;
	hPosOut = posH.xyz;
	float2 uv = posH.xy * 0.5f + float2(1, 1) * 0.5f;
	uv.y = 1 - uv.y; // flip Y uv
	float fragDist = viewPos.z; // depth in view position
	float backgroundDist = tex_vpos.Sample(smp, uv).z;
	float depthDiff = fragDist - backgroundDist;
	bool isBehind = (depthDiff > 0);
	return isBehind;
}

#define MAX_STEPS 20
#define ENHANCE_STEPS 5
#define MAX_DEPTH_DIFF 0.03f
#define MAX_RAY_DIST 2.f

void enhanceEdge(in out float3 viewPosFront, in out float2 uvPosFront, in out float3 viewPosBehind, in out float2 uvPosBehind) {
	for (int i = 0; i < ENHANCE_STEPS; i++) {
		float3 midPos = (viewPosBehind + viewPosFront) / 2.f;
		float3 midPosH;
		if (isBehindBackground(midPos, midPosH)) {
			viewPosBehind = midPos;
			uvPosBehind = H2UV(midPosH);
		}
		else {
			viewPosFront = midPos;
			uvPosFront = H2UV(midPosH);
		}
	}
}

float2 rot90(float2 p) {
	return float2(-p.y, p.x);
}
bool rayPlaneIntersection(float3 Rp, float3 Rn, float3 Pp, float3 Pn, out float t) {
	float divider = dot(Rn, Pn);
	if (abs(divider) < 0.0001f)
		return false; // parallel with plane
	t = -dot(Rp - Pp, Pn) / divider;
	return true;
}
float3 frustumCollisionPoint(float3 pos, float3 dir) {
	float t = -1.f;
	float tempT = 0.f;
	float2 verPlaneOffset = float2(cos(cb_fieldOfView / 2.f), sin(cb_fieldOfView / 2.f));
	float2 horPlaneOffset = normalize(float2(verPlaneOffset.x, verPlaneOffset.y * cb_aspectRatio));
	float3 planePos;
	float3 planeDir;
	// near plane
	planePos = float3(0, 0, cb_nearPlane);
	planeDir = float3(0, 0, 1);
	if (rayPlaneIntersection(pos, dir, planePos, planeDir, tempT) && tempT >= 0.f && (tempT < t || t == -1)) {
		t = tempT;
	}
	// far plane
	planePos = float3(0, 0, cb_farPlane); // far plane is probably far away. Should lower reflection distance
	planeDir = float3(0, 0, -1);
	if (rayPlaneIntersection(pos, dir, planePos, planeDir, tempT) && tempT >= 0.f && (tempT < t || t == -1)) {
		t = tempT;
	}
	// left plane
	planePos = float3(-horPlaneOffset.y, 0, horPlaneOffset.x);
	planeDir = float3(-planePos.z, 0, planePos.x); // 90 rot Y-axis
	if (rayPlaneIntersection(pos, dir, planePos, planeDir, tempT) && tempT >= 0.f && (tempT < t || t == -1)) {
		t = tempT;
	}
	// right plane
	planePos = float3(horPlaneOffset.y, 0, horPlaneOffset.x);
	planeDir = float3(-planePos.z, 0, planePos.x); // 90 rot Y-axis
	if (rayPlaneIntersection(pos, dir, planePos, planeDir, tempT) && tempT >= 0.f && (tempT < t || t == -1)) {
		t = tempT;
	}
	// top plane
	planePos = float3(0, verPlaneOffset.y, verPlaneOffset.x);
	planeDir = float3(0, -planePos.z, planePos.y); // 90 rot X-axis
	if (rayPlaneIntersection(pos, dir, planePos, planeDir, tempT) && tempT >= 0.f && (tempT < t || t == -1)) {
		t = tempT;
	}
	// bottom plane
	planePos = float3(0, -verPlaneOffset.y, verPlaneOffset.x);
	planeDir = float3(0, -planePos.z, planePos.y); // 90 rot X-axis
	if (rayPlaneIntersection(pos, dir, planePos, planeDir, tempT) && tempT >= 0.f && (tempT < t || t == -1)) {
		t = tempT;
	}
	return pos + dir * t;
}

float stepDistribution(float x) {
	float f1 = x * x;
	float f2 = x * 0.5f;
	return f1 * x + f2 * (1.f - x); // lerp
}

float fadeFunc(float x) {
	return pow(1.f - sin(x * (3.1415f / 2.f)), 2);
}

float4 main(v2p ip) : SV_TARGET
{
	float2 uv = ip.uv;
	float3 viewPos = tex_vpos.Sample(smp, uv).xyz;
	float3 color = tex_summarize.Sample(smp, uv).rgb;
	//float3 col = color;
	float3 col = float3(0,0,0);

	// deferred maps
	float roughness = tex_roughness.Sample(smp, uv).x;
	float metallicness = tex_metallicness.Sample(smp, uv).x;
	if (metallicness > 0) {
		float3 reflectedCol = float3(0,0,0);
		float3 normal = tex_normal.Sample(smp, uv).xyz;

		float3 reflectedNormal = reflect(normalize(viewPos), normal);

		float3 frustumEdgePos = frustumCollisionPoint(viewPos, reflectedNormal);

		float2 uvStart = uv;
		float2 uvEnd = V2UV(frustumEdgePos);
		float2 uvDiff = uvEnd - uvStart;

		int steps = MAX_STEPS;
		float rayLength = length(frustumEdgePos - viewPos); // limit to edge of screen
		rayLength = min(rayLength, MAX_RAY_DIST); // limit to max ray dist
		float reflectedDistance = 0;
		float edgeDistance = 0;
		float2 reflectedUV = float2(0, 0);
		float3 prePos = viewPos;
		float2 preUV = uv;
		bool isBehind = false;
		[unroll(MAX_STEPS)]
		for (int i = 0; i < steps; i++)
		{
			float f = 0.01f + 0.99 * float(i + 1) / steps;
			float3 samplePosH;
			float3 viewSample = viewPos + reflectedNormal * stepDistribution(f) * rayLength;
			if (isBehindBackground(viewSample, samplePosH)) {
				if (!isBehind) {
					isBehind = true;
					float3 posFront = prePos;
					float2 uvFront = preUV;
					float3 posBehind = viewSample;
					float2 uvBehind = H2UV(samplePosH);
					enhanceEdge(posFront, uvFront, posBehind, uvBehind);

					float viewDist = posBehind.z;
					float backgroundDist = tex_vpos.Sample(smp, uvBehind).z;
					float viewDepthDiff = viewDist - backgroundDist;
					if (viewDepthDiff > 0.f && viewDepthDiff < MAX_DEPTH_DIFF) {
						reflectedCol = tex_summarize.Sample(smp, uvBehind).rgb;
						reflectedDistance = length(posBehind - viewPos);
						edgeDistance = length(frustumEdgePos - posBehind);
						reflectedUV = uvBehind;
						break;
					}
				}
			}
			else {
				isBehind = false;
			}
			prePos = viewSample;
			preUV = H2UV(samplePosH);
		}

		float reflectionFade = fadeFunc(saturate(reflectedDistance / MAX_RAY_DIST));
		float edgeFade = fadeFunc(1.f - saturate(edgeDistance / 0.5f));
		reflectedCol *= reflectionFade * edgeFade;
		col = reflectedCol * metallicness;

		col = float3(reflectedUV, reflectionFade * edgeFade);
	}

	return float4(col, 1.0f);
}