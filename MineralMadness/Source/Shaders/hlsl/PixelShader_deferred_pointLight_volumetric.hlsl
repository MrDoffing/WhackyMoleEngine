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

#define LIGHT_COUNT 32
cbuffer LightData : register(b2)
{
	int cb_light_count;
	int3 cb_padding;
	PointLight cb_lights[LIGHT_COUNT];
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
SamplerState smp;

#define INTEGRAL_STEPS 5

float4 main(v2p ip) : SV_TARGET
{
	float2 uv = ip.hPos.xy / cb_size.xy;

	// deferred maps
	float3 vpos = tex_view.Sample(smp, uv).xyz; // view space

	float distanceToCam = length(vpos);
	float3 toCam = normalize(-vpos.xyz);
	float texelStep = sin(cb_frustum.fieldOfView / cb_size.y); // texel height per distance unit (volume of texel increase by distance from camera)

	float3 volumetricFogCol = float3(0, 0, 0);
	for (int i = 0; i < cb_light_count; i++)
	{
		PointLight light = cb_lights[i];

		float3 rayPos = float3(0, 0, 0);
		float3 rayDir = normalize(-toCam);

		float2 t = float2(0, 0);
		if (intersectSphere_volumetric(rayPos, rayDir, light.position, light.radius, t) && t.x < distanceToCam)
		{
			float collBeginT = t.x;
			float collEndT = t.y;
			t.y = min(distanceToCam, t.y); // limit to background

			// analytical algorithm with riemann sum apporximation (calcs radiance from collision entry to collision exit (or background geometry if closer))
			float midT = (collBeginT + collEndT) / 2.f;
			float shortestDistToLight = length(light.position - midT * rayDir + rayPos);
			float integralBegin = t.x - midT;
			float integralEnd = t.y - midT;
			float integralLength = integralEnd - integralBegin;
			float integralStep = integralLength / float(INTEGRAL_STEPS - 1);
			float integralSamples[INTEGRAL_STEPS];
			for (int i = 0; i < INTEGRAL_STEPS; i++) {
				integralSamples[i] = sampleRadianceOnPoint_pointLight(integralBegin + integralStep * i, shortestDistToLight, light.radius, cb_vls.pointlight_absorbptionCoefficient);
			}
			float radianceRiemannSum = 0.f;
			for (int j = 0; j < INTEGRAL_STEPS - 1; j++) {
				float minSample = min(integralSamples[j + 0], integralSamples[j + 1]);
				float maxSample = max(integralSamples[j + 0], integralSamples[j + 1]);
				radianceRiemannSum += minSample + (maxSample - minSample) * 0.5f;
			}
			float lightAttenuation = exp(-length(light.position) * cb_vls.absorbptionCoefficient_toEye);
			float radiance = integralStep * radianceRiemannSum;
			float marchingCubeAlgRadianceTransformFactor = 0.021f; // factor to get same effect as ray marching algorithm
			volumetricFogCol += light.color * radiance * lightAttenuation * marchingCubeAlgRadianceTransformFactor;
		}
	}
	float3 col = volumetricFogCol * cb_vls.pointlight_fogIntensity;
	return float4(col, 1.0f);
}