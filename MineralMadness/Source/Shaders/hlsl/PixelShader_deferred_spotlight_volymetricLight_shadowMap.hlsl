#include "Headers/LightRendering.hlsli"
#include "Headers/Math.hlsli"
#include "Headers/VolumetricLighting.hlsli"
#include "Headers/ShadowMapping.hlsli"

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
	Spotlight cb_light;
}
cbuffer camBuffer : register(b4)
{
	CameraMatrices cb_camMatrices;
};
cbuffer ShadowMapProjectionProperties : register(b5)
{
	FrustumProperties cb_sm_cam;
};

cbuffer VolymetricLightSettings : register(b3)
{
	VolymetricLightSettings cb_vls;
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

#define INTEGRAL_STEPS 5

bool sampleInLight(float3 position, Spotlight light)
{
	float3 lightViewPos = mul(float4(position, 1), light.viewMat).xyz; // view position
	float4 shadowMapPosH = mul(float4(lightViewPos, 1.f), cb_camMatrices.projMatrix);
	shadowMapPosH.xyz /= shadowMapPosH.w;
	float2 shadowMapUV = shadowMapPosH.xy * 0.5f + float2(1, 1) * 0.5f;
	shadowMapUV.y = 1 - shadowMapUV.y; // flip Y uv
	float pixelDepth = lightViewPos.z;
	float shadowMapDepth = linearizeDepth(tex_shadow.Sample(smp, shadowMapUV).x, cb_sm_cam) + SHADOW_BIAS;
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
			const int samples = cb_vls.spotlight_samples;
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

	return float4(volumetricFogCol * cb_vls.spotlight_fogIntensity, 1.f);
}