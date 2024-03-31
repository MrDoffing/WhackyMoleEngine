struct v2p
{
	float4 hPos : SV_POSITION;
	float2 uv : TEXCOORD;
};

cbuffer ClientSize : register(b0)
{
	float4 cb_size;
};

#define SPOTLIGHTBATCH_COUNT 64
struct Spotlight
{
	float3 position;
	float radius;
	float3 direction;
	float angle;
	float3 color;
	float falloffPower;
	float4x4 viewMat;
	float intensity;
	float3 padding;
};
cbuffer LightData : register(b2)
{
	Spotlight cb_light;
}
cbuffer camBuffer : register(b4)
{
	float4x4 cb_viewMatrix; // in world space (cannot use in this shader)
	float4x4 cb_projMatrix;
	float4x4 cb_viewProjMatrix;
};
cbuffer ShadowMapProjectionProperties : register(b5)
{
	float cb_sm_fieldOfView;
	float cb_sm_aspectRatio;
	float cb_sm_nearPlane;
	float cb_sm_farPlane;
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

cbuffer ProjectionProperties : register(b6)
{
	float cb_fieldOfView;
	float cb_aspectRatio;
	float cb_nearPlane;
	float cb_farPlane;
};

Texture2D tex_view : register(t0);
Texture2D tex_shadow : register(t11);
SamplerState smp : register(s0);

#define HalfPI 1.570796327f
#define SHADOW_BIAS 0.00f

float map(float x, float min, float max, float newMin, float newMax) {
	float norm = (x - min) / (max - min);
	return newMin + norm * (newMax - newMin);
}

// Attentuation is an optimization of the attenuation func (1/x^2). Has limited range and brightness. Generally lower brightness.
// Note: Radius of light depends on light's intensity.
float3 lightRadiance_limitedSquared(float distanceToLight, float intensity, float3 color) {
	// Note: variable 'convertedLightIntensity' is also the range of the light.
	float convertedLightIntensity = pow(intensity, 0.25f) * 3.1953f; // converts light intensity to approximate brightness of attenuation func 1/x^2.
	float attenuation = (1.0f - sqrt(sin(saturate(distanceToLight / convertedLightIntensity) * HalfPI))) * convertedLightIntensity; // linear limited attenuation, needs to be squared.
	float squaredAttenuation = attenuation * attenuation;
	float3 radiance = color * squaredAttenuation;
	return radiance;
}

// Linearize depth from shadow map camera
float linearizeDepth(float depth)
{
	float n = cb_sm_nearPlane; // camera z near
	float f = cb_sm_farPlane; // camera z far    
	return (f * n) / (f + depth * (n - f));
}

// Source: https://viclw17.github.io/2018/07/16/raytracing-ray-sphere-intersection/ 
bool sphereIntersection(float3 rayPoint, float3 rayDir, float3 spherePoint, float sphereRadius, out float2 t)
{
	t = float2(0, 0);

	float3 sphereToRay = rayPoint - spherePoint;
	float a = dot(rayDir, rayDir);
	float b = 2 * dot(rayDir, sphereToRay);
	float c = dot(sphereToRay, sphereToRay) - sphereRadius * sphereRadius;

	float det = b * b - 4 * a * c;
	if (det < 0)
		return false;

	float t1 = (-b + sqrt(det)) / (2 * a);
	float t2 = (-b - sqrt(det)) / (2 * a);
	t.x = min(t1, t2);
	t.y = max(t1, t2);
	return true;
}

bool coneIntersection(float3 rayPos, float3 rayDir, float3 conePos, float4x4 viewMat, float coneAngle, out float2 t)
{
	rayPos -= conePos; // recenter
	rayPos = mul(float4(rayPos, 0.f), viewMat).xyz; // in cone system
	rayDir = mul(float4(rayDir, 0.f), viewMat).xyz; // in cone system

	t = float2(0, 0);
	float tanv = tan(coneAngle);
	float tan2v = tanv * tanv;
	float3 A = rayDir;
	float3 B = rayPos;
	float K = A.x * A.x + A.y * A.y - A.z * A.z * tan2v;
	float P = 2 * (A.x * B.x + A.y * B.y - A.z * B.z * tan2v) / K;
	float Q = (B.x * B.x + B.y * B.y - B.z * B.z * tan2v) / K;
	float pqDelta = (P * P / 4) - Q;
	bool intersection = pqDelta >= 0.f;
	if (intersection) {
		float sqrtDelta = sqrt(pqDelta);
		float t1 = -P / 2 - sqrtDelta;
		float t2 = -P / 2 + sqrtDelta;
		t.x = min(t1, t2);
		t.y = max(t1, t2);
	}
	return intersection;
}

bool spotlightIntersection(float3 rayPos, float3 rayDir, float3 conePos, float3 coneDir, float coneAngle, float coneRadius, float4x4 viewMat, out float2 t)
{
	t = float2(0, 0);

	int tCount = 0;
	float validTs[4];

	float2 sphereT = float2(0, 0);
	if (sphereIntersection(rayPos, rayDir, conePos, coneRadius, sphereT)) {
		float3 txP = rayPos + rayDir * sphereT.x - conePos;
		float3 tyP = rayPos + rayDir * sphereT.y - conePos;
		bool txValid = (acos(dot(normalize(txP), coneDir)) < coneAngle);
		bool tyValid = (acos(dot(normalize(tyP), coneDir)) < coneAngle);
		if (txValid)
			validTs[tCount++] = sphereT.x;
		if (tyValid)
			validTs[tCount++] = sphereT.y;
	}
	else {
		return false;
	}

	float2 coneT = float2(0, 0);
	if (coneIntersection(rayPos, rayDir, conePos, viewMat, coneAngle, coneT)) {
		float3 txP = rayPos + rayDir * coneT.x - conePos;
		float3 tyP = rayPos + rayDir * coneT.y - conePos;
		bool txValid = (dot(txP, coneDir) > 0 && length(txP) < coneRadius);
		bool tyValid = (dot(tyP, coneDir) > 0 && length(tyP) < coneRadius);
		if (txValid)
			validTs[tCount++] = coneT.x;
		if (tyValid)
			validTs[tCount++] = coneT.y;
	}

	if (tCount >= 2) {
		t.x = min(validTs[0], validTs[1]);
		t.x = max(t.x, 0);
		t.y = max(validTs[0], validTs[1]);
	}
	else
		return false;

	return true;
}

#define INTEGRAL_STEPS 5
float sampleRadianceOnPoint(float3 pos, Spotlight light, float attenuationFactor) {
	float3 lightToPos = pos - light.position;
	float distToOrigin = length(lightToPos);
	float normDist = saturate(distToOrigin / light.radius);
	float radiance = exp(-normDist * attenuationFactor) * (1.f - normDist);
	// Spotlight falloff
	float p_angle = acos(dot(lightToPos / distToOrigin, light.direction));
	float angleFalloff = saturate(1.f - pow(abs(p_angle / light.angle), light.falloffPower)); // smooth light
	radiance *= angleFalloff;
	return radiance;
}

bool sampleInLight(float3 position, Spotlight light)
{
	float3 lightViewPos = mul(float4(position, 1), light.viewMat).xyz; // view position
	float4 shadowMapPosH = mul(float4(lightViewPos, 1.f), cb_projMatrix);
	shadowMapPosH.xyz /= shadowMapPosH.w;
	float2 shadowMapUV = shadowMapPosH.xy * 0.5f + float2(1, 1) * 0.5f;
	shadowMapUV.y = 1 - shadowMapUV.y; // flip Y uv
	float pixelDepth = lightViewPos.z;
	float shadowMapDepth = linearizeDepth(tex_shadow.Sample(smp, shadowMapUV).x) + SHADOW_BIAS;
	bool visible = pixelDepth < shadowMapDepth;
	return visible;
}

float3 RayMarchFog(float3 p1, float3 p2, int samples, Spotlight light)
{
	// analytical algorithm with riemann sum apporximation (calcs radiance from collision entry to collision exit (or background geometry if closer))
	float3 rayPos = p1;
	float3 rayDir = p2 - p1;
	float rayDist = length(rayDir);
	rayDir /= rayDist;
	float integralStep = rayDist / float(INTEGRAL_STEPS - 1);
	float integralSamples[INTEGRAL_STEPS];
	for (int i = 0; i < INTEGRAL_STEPS; i++) {
		float3 integralPoint = rayPos + rayDir * integralStep * i;
		integralSamples[i] = sampleRadianceOnPoint(integralPoint, light, cb_vls_spotlight_absorbptionCoefficient);
	}
	float radianceRiemannSum = 0.f;
	for (int j = 0; j < INTEGRAL_STEPS - 1; j++) {
		float minSample = min(integralSamples[j + 0], integralSamples[j + 1]);
		float maxSample = max(integralSamples[j + 0], integralSamples[j + 1]);
		radianceRiemannSum += minSample + (maxSample - minSample) * 0.5f;
	}
	float lightAttenuation = exp(-length(light.position) * cb_vls_absorbptionCoefficient_toEye);
	float radiance = integralStep * radianceRiemannSum;
	float marchingCubeAlgRadianceTransformFactor = 0.03f; // factor to get same effect as ray marching algorithm
	float3 volLight = light.color * radiance * lightAttenuation * marchingCubeAlgRadianceTransformFactor;
	return volLight;
}

float3 iterateEdge(float3 p1, float3 p2, int iterations, Spotlight light)
{
	bool vis1 = sampleInLight(p1, light);
	bool vis2 = sampleInLight(p1, light);
	float3 visibleP = (vis1 ? p1 : p2);
	float3 hiddenP = (vis1 ? p2 : p1);
	float3 midP = (p1 + p2) / 2;
	[unroll(3)]
	for (int i = 0; i < iterations; i++)
	{
		bool visible = sampleInLight(midP, light);
		if (visible)
			visibleP = midP;
		else
			hiddenP = midP;
		midP = (visibleP + hiddenP) / 2;
	}
	return midP;
}

float4 main(v2p ip) : SV_TARGET
{
	float2 uv = ip.hPos.xy / cb_size.xy;

	// deferred maps
	float3 vpos = tex_view.Sample(smp, uv).xyz;

	float3 toCam = normalize(-vpos.xyz);

	Spotlight light = cb_light;
	float3 volumetricFogCol = 0;

	float2 t = float2(0, 0);
	float3 rayPos = float3(0, 0, 0) /* + float3(1, 1, 1) * 0.03f * float3(f1, f2, f3)*/;
	float3 rayDir = -toCam;
	if (spotlightIntersection(rayPos, rayDir, light.position, light.direction, light.angle, light.radius, light.viewMat, t))
	{
		float depth = length(vpos); // t to background surface
		float tmin = min(t.x, t.y);
		float tmax = max(t.x, t.y);
		if (tmin < depth)
		{
			tmax = min(tmax, depth);
			float width = abs(tmax - tmin);

			float3 pBegin = rayPos + rayDir * tmin;
			float3 pEnd = rayPos + rayDir * tmax;
			float3 rayCurrPos = pBegin;
			const int samples = cb_vls_spotlight_samples;
			float3 step = (pEnd - pBegin) / samples;
			float3 inScatteredLight = 0;
			bool previousVisibility = false;
			float3 enterLight = float3(0, 0, 0);
			float3 exitLight = float3(0, 0, 0);
			[unroll(15)]
			for (int j = 0; j < samples + 1; j++)
			{
				float3 p = rayCurrPos;

				bool visible = sampleInLight(p, light);
				if (j == 0)
				{
					previousVisibility = visible;
					if (visible)
						enterLight = p;
				}
				else
				{
					if (previousVisibility != visible)
					{
						if (visible)
						{
							enterLight = iterateEdge(p, p - step, 3, light);
						}
						else
						{
							exitLight = iterateEdge(p, p - step, 3, light);
							inScatteredLight += RayMarchFog(enterLight, exitLight, 9, light);
						}
					}
					previousVisibility = visible;
				}

				rayCurrPos += step;
			}
			if (previousVisibility == true)
			{
				exitLight = rayCurrPos - step;
				inScatteredLight += RayMarchFog(enterLight, exitLight, 9, light);
			}

			volumetricFogCol += inScatteredLight;
		}
	}

	return float4(volumetricFogCol * cb_vls_spotlight_fogIntensity, 1.f);
}