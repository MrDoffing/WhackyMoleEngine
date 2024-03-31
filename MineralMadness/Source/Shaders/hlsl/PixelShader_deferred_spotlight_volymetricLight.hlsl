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
	int cb_lightCount;
	float3 cb_padding_LightData;
	Spotlight cb_lights[SPOTLIGHTBATCH_COUNT];
}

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

cbuffer ProjectionProperties : register(b4)
{
	float cb_fieldOfView;
	float cb_aspectRatio;
	float cb_nearPlane;
	float cb_farPlane;
};

Texture2D tex_view : register(t0);
SamplerState smp : register(s0);

#define HalfPI 1.570796327f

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
		if(txValid)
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

float4 main(v2p ip) : SV_TARGET
{
	float2 uv = ip.hPos.xy / cb_size.xy;
	// deferred maps
	float3 vpos = tex_view.Sample(smp, uv).xyz;

	float3 toCam = normalize(-vpos.xyz);
	float texelStep = sin(cb_fieldOfView / cb_size.y); // texel height per distance unit (volume of texel increase by distance from camera)

	float3 volumetricFogCol = 0;
	float originalColOpticalDepth = 0;
	for (int i = 0; i < cb_lightCount; i++)
	{
		Spotlight light = cb_lights[i];

		float2 t = float2(0, 0);
		if (spotlightIntersection(float3(0, 0, 0), -toCam, light.position, light.direction, light.angle, light.radius, light.viewMat, t))
		{
			float depth = length(vpos); // t to background surface
			float tmin = min(t.x, t.y);
			float tmax = max(t.x, t.y);
			if (tmin < depth)
			{
				tmax = min(depth, tmax); // clamp to background depth
				float width = abs(tmax - tmin);

				bool algMode = 1;
				if (algMode) { // analytical algorithm with riemann sum apporximation (calcs radiance from collision entry to collision exit (or background geometry if closer))
					float integralBegin = tmin;
					float integralEnd = tmax;
					float integralLength = integralEnd - integralBegin;
					float integralStep = integralLength / float(INTEGRAL_STEPS - 1);
					float integralSamples[INTEGRAL_STEPS];
					for (int i = 0; i < INTEGRAL_STEPS; i++) {
						float3 integralPoint = -toCam * (integralBegin + integralStep * i);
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
					volumetricFogCol += light.color * radiance * lightAttenuation * marchingCubeAlgRadianceTransformFactor;
				}
				if (!algMode) { // ray marching algorithm
					float3 pBegin = -toCam * tmin;
					float3 pEnd = -toCam * tmax;
					float3 rayPos = pBegin;
					int samples = cb_vls_spotlight_samples;
					float3 rayStep = (pEnd - pBegin) / (samples - 1);
					float stepLength = length(rayStep);
					float3 inScatteredLight = 0;
					for (int j = 0; j < samples; j++)
					{
						// Spotlight falloff
						float p_angle = acos(dot(normalize(rayPos - light.position), light.direction));
						float angleFalloff = saturate(1 - pow(abs(p_angle / light.angle), light.falloffPower)); // smooth light

						// Vector parameters
						float3 deltaLinePos = rayPos + rayStep / 2.f;
						float3 deltaLineToEye = -deltaLinePos;
						float deltaLineToEyeLength = length(deltaLineToEye);
						deltaLineToEye /= deltaLineToEyeLength; // normalize
						float3 deltaLineToLight = light.position - rayPos;
						float deltaLineToLightLength = length(deltaLineToLight);
						deltaLineToLight /= deltaLineToLightLength;

						// base strength
						float3 volLight = light.intensity * light.color;

						// Factor of light on delta line
						float3 p1 = rayPos; // start pos on delta line
						float3 p2 = rayPos + rayStep; // end pos on delta line
						float angleBetweenDeltaLinePoints = acos(clamp(dot(normalize(p1 - light.position), normalize(p2 - light.position)), -1, 1)); // angle between delta line points
						volLight *= angleBetweenDeltaLinePoints / (3.1415f * 2.f); // delta line factor

						// Amount of light that reaches delta line
						float lightDistNorm = saturate(deltaLineToLightLength / light.radius); // normalize by radius
						volLight *= exp(-lightDistNorm * cb_vls_spotlight_absorbptionCoefficient) * (1 - lightDistNorm);

						// Amount of light that scatter along delta line
						float scatterDeltaDist = texelStep * deltaLineToEyeLength; // delta line thickness
						float scatterDeltaNormDist = saturate(scatterDeltaDist / light.radius); // normalize dist by light radius
						float scatterRadiance = 1.0f - exp(-scatterDeltaNormDist * cb_vls_spotlight_absorbptionCoefficient) * (1.0f - scatterDeltaNormDist); // amount that scatter along delta line.

						// Amount of scattered light that get reflected back to eye
						float scatterDotToEye = dot(normalize(light.position - deltaLinePos), normalize(-deltaLinePos));
						float scatterAngleCoefficient = map(pow(saturate(scatterDotToEye), 1), 0, 1, 0.3f, 1); // Mie Scattering
						//volLight *= scatterRadiance * scatterAngleCoefficient;
						volLight *= scatterAngleCoefficient;

						// Amount of reflected light that reaches eye
						volLight *= exp(-deltaLineToEyeLength * cb_vls_absorbptionCoefficient_toEye);

						// Accumulate light
						inScatteredLight += volLight * angleFalloff;

						rayPos += rayStep;
					}

					volumetricFogCol += inScatteredLight;
				}
			}
		}
	}
	return float4(volumetricFogCol * cb_vls_spotlight_fogIntensity, 1.f);
}