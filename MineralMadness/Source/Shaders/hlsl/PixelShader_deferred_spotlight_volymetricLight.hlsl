#include "Headers/LightRendering.hlsli"
#include "Headers/Math.hlsli"
#include "Headers/VolumetricLighting.hlsli"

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
cbuffer LightData : register(b2)
{
	int cb_lightCount;
	float3 cb_padding_LightData;
	Spotlight cb_lights[SPOTLIGHTBATCH_COUNT];
}

cbuffer VolymetricLightSettings : register(b3)
{
	VolymetricLightSettings cb_vls;
};

cbuffer ProjectionProperties : register(b4)
{
	FrustumProperties cb_frustum;
};

Texture2D tex_view : register(t0);
SamplerState smp : register(s0);

#define INTEGRAL_STEPS 5

float4 main(v2p ip) : SV_TARGET
{
	float2 uv = ip.hPos.xy / cb_size.xy;
	// deferred maps
	float3 vpos = tex_view.Sample(smp, uv).xyz;

	float3 toCam = normalize(-vpos.xyz);
	float texelStep = sin(cb_frustum.fieldOfView / cb_size.y); // texel height per distance unit (volume of texel increase by distance from camera)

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
						integralSamples[i] = sampleRadianceOnPoint_spotlight(integralPoint, light, cb_vls.spotlight_absorbptionCoefficient);
					}
					float radianceRiemannSum = 0.f;
					for (int j = 0; j < INTEGRAL_STEPS - 1; j++) {
						float minSample = min(integralSamples[j + 0], integralSamples[j + 1]);
						float maxSample = max(integralSamples[j + 0], integralSamples[j + 1]);
						radianceRiemannSum += minSample + (maxSample - minSample) * 0.5f;
					}
					float lightAttenuation = exp(-length(light.position) * cb_vls.absorbptionCoefficient_toEye);
					float radiance = integralStep * radianceRiemannSum;
					float marchingCubeAlgRadianceTransformFactor = 0.03f; // factor to get same effect as ray marching algorithm
					volumetricFogCol += light.color * radiance * lightAttenuation * marchingCubeAlgRadianceTransformFactor;
				}
				if (!algMode) { // ray marching algorithm
					float3 pBegin = -toCam * tmin;
					float3 pEnd = -toCam * tmax;
					float3 rayPos = pBegin;
					int samples = cb_vls.spotlight_samples;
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
						volLight *= exp(-lightDistNorm * cb_vls.spotlight_absorbptionCoefficient) * (1 - lightDistNorm);

						// Amount of light that scatter along delta line
						float scatterDeltaDist = texelStep * deltaLineToEyeLength; // delta line thickness
						float scatterDeltaNormDist = saturate(scatterDeltaDist / light.radius); // normalize dist by light radius
						float scatterRadiance = 1.0f - exp(-scatterDeltaNormDist * cb_vls.spotlight_absorbptionCoefficient) * (1.0f - scatterDeltaNormDist); // amount that scatter along delta line.

						// Amount of scattered light that get reflected back to eye
						float scatterDotToEye = dot(normalize(light.position - deltaLinePos), normalize(-deltaLinePos));
						float scatterAngleCoefficient = map(pow(saturate(scatterDotToEye), 1), 0, 1, 0.3f, 1); // Mie Scattering
						//volLight *= scatterRadiance * scatterAngleCoefficient;
						volLight *= scatterAngleCoefficient;

						// Amount of reflected light that reaches eye
						volLight *= exp(-deltaLineToEyeLength * cb_vls.absorbptionCoefficient_toEye);

						// Accumulate light
						inScatteredLight += volLight * angleFalloff;

						rayPos += rayStep;
					}

					volumetricFogCol += inScatteredLight;
				}
			}
		}
	}
	return float4(volumetricFogCol * cb_vls.spotlight_fogIntensity, 1.f);
}