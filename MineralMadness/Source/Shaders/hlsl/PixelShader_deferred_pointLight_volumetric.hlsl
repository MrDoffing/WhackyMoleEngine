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
struct PointLight
{
    float3 position;
    float radius;
    float3 color;
    float intensity;
};
cbuffer LightData : register(b2)
{
    int cb_light_count;
    int3 cb_padding;
    PointLight cb_lights[LIGHT_COUNT];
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
SamplerState smp;

float map(float x, float min, float max, float newMin, float newMax) {
    float norm = (x - min) / (max - min);
    return newMin + norm * (newMax - newMin);
}

// Attentuation is an optimization of the attenuation func (1/x^2). Has limited range and brightness. Generally lower brightness.
// Note: Radius of light depends on light's intensity.
float3 lightRadiance_limitedSquared(float distanceToLight, float intensity, float3 color) {
    // Note: variable 'convertedLightIntensity' is also the range of the light.
    float convertedLightIntensity = pow(intensity, 0.25f) * 3.1953f; // converts light intensity to approximate brightness of attenuation func 1/x^2.
    float attenuation = (1.0f - sqrt(sin(saturate(distanceToLight / convertedLightIntensity) * 1.570796327f))) * convertedLightIntensity; // linear limited attenuation, needs to be squared.
    float squaredAttenuation = attenuation * attenuation;
    float3 radiance = color * squaredAttenuation;
    return radiance;
}

// Source: https://viclw17.github.io/2018/07/16/raytracing-ray-sphere-intersection/ 
bool intersectSphere(float3 rayPoint, float3 rayDir, float3 spherePoint, float sphereRadius, out float2 t)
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

bool intersectSphere_volumetric(float3 rayPoint, float3 rayDir, float3 spherePoint, float sphereRadius, out float2 t)
{
    if (intersectSphere(rayPoint, rayDir, spherePoint, sphereRadius, t))
    {
        if (length(rayPoint - spherePoint) < sphereRadius) // inside sphere
        {
            t.x = 0; // viewpoint is smallest t which is zero
            return true;
        }
        else // outside sphere
        {
            if (t.y < 0) 
                return false; // sphere is behind
            else
                return true; // sphere is infront
        }
    }
    else
        return false;
}

#define INTEGRAL_STEPS 5
float sampleRadianceOnPoint(float x, float y, float lightRadius, float attenuationFactor) {
    float distToOrigin = length(float2(x, y));
    float normDist = distToOrigin / lightRadius;
    float radiance = exp(-normDist * attenuationFactor) * (1.f - normDist);
    return radiance;
}

float4 main(v2p ip) : SV_TARGET
{
    float2 uv = ip.hPos.xy / cb_size.xy;

	// deferred maps
    float3 vpos = tex_view.Sample(smp, uv).xyz; // view space

    float distanceToCam = length(vpos);
    float3 toCam = normalize(-vpos.xyz);
    float texelStep = sin(cb_fieldOfView / cb_size.y); // texel height per distance unit (volume of texel increase by distance from camera)
    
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
            t.y = min(distanceToCam, t.y);
            
            /* Cheapest algorithm but doesnt consider background geometry and therefore produce ugly results if there is any occluding geometry. */
            //if (0) { // analytical approximation algorithm (calcs radiance along entire sphere collision)
            //    float3 shortestDistToLight = length(light.position - (collBeginT + collEndT) / 2.f * rayDir + rayPos);
            //    float approxInput = shortestDistToLight / light.radius;
            //    float constantW = 1.7f;
            //    float constantH = 0.735758882343f;
            //    float normApproxRadiance = exp(-approxInput * approxInput * constantW * constantW) * constantH * (1.f - approxInput * approxInput);
            //    float radiance = normApproxRadiance * light.radius; // scales linearly with radius
            //    float perpTexelWidth = texelStep * length(light.position);
            //    float lightAttenuation = exp(-length(light.position) * cb_vls_absorbptionCoefficient_toEye);
            //    float marchingCubeAlgRadianceTransformFactor = 0.021f; // factor to get same effect as marching cube algorithm
            //    volumetricFogCol += light.color * radiance * (perpTexelWidth / light.radius) * lightAttenuation * marchingCubeAlgRadianceTransformFactor;
            //}
            if (1) { // analytical algorithm with riemann sum apporximation (calcs radiance from collision entry to collision exit (or background geometry if closer))
                float midT = (collBeginT + collEndT) / 2.f;
                float shortestDistToLight = length(light.position - midT * rayDir + rayPos);
                float integralBegin = t.x - midT;
                float integralEnd = t.y - midT;
                float integralLength = integralEnd - integralBegin;
                float integralStep = integralLength / float(INTEGRAL_STEPS - 1);
                float integralSamples[INTEGRAL_STEPS];
                for (int i = 0; i < INTEGRAL_STEPS; i++) {
                    integralSamples[i] = sampleRadianceOnPoint(integralBegin + integralStep * i, shortestDistToLight, light.radius, 1.f /*cb_vls_pointlight_absorbptionCoefficient*/);
                }
                float radianceRiemannSum = 0.f;
                for (int i = 0; i < INTEGRAL_STEPS - 1; i++) {
                    float minSample = min(integralSamples[i + 0], integralSamples[i + 1]);
                    float maxSample = max(integralSamples[i + 0], integralSamples[i + 1]);
                    radianceRiemannSum += minSample + (maxSample - minSample) * 0.5f;
                }
                float perpTexelWidth = texelStep * length(light.position);
                float lightAttenuation = exp(-length(light.position) * cb_vls_absorbptionCoefficient_toEye);
                float radiance = integralStep * radianceRiemannSum;
                float marchingCubeAlgRadianceTransformFactor = 0.021f; // factor to get same effect as marching cube algorithm
                volumetricFogCol += light.color * radiance * (perpTexelWidth / light.radius) * lightAttenuation * marchingCubeAlgRadianceTransformFactor;
            }
            if (0) { // marching cube algorithm
                int samples = cb_vls_pointlight_samples;
                rayPos = rayDir * t.x;
                float3 rayStep = rayDir * (t.y - t.x) / (samples - 1);
                float stepLength = length(rayStep);
                for (int s = 0; s < samples; s++)
                {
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
                    volLight *= exp(-lightDistNorm * cb_vls_pointlight_absorbptionCoefficient) * (1 - lightDistNorm);

                    // Amount of light that scatter along delta line
                    float scatterDeltaDist = texelStep * deltaLineToEyeLength; // delta line thickness
                    float scatterDeltaNormDist = saturate(scatterDeltaDist / light.radius); // normalize dist by light radius
                    float scatterRadiance = 1.0f - exp(-scatterDeltaNormDist * cb_vls_pointlight_absorbptionCoefficient) * (1.0f - scatterDeltaNormDist); // amount that scatter along delta line.

                    // Amount of scattered light that get reflected back to eye
                    float scatterDotToEye = dot(normalize(light.position - deltaLinePos), normalize(-deltaLinePos));
                    float scatterAngleCoefficient = map(pow(saturate(scatterDotToEye), 1), 0, 1, 0.3f, 1); // Mie Scattering
                    volLight *= scatterRadiance * scatterAngleCoefficient;

                    // Amount of reflected light that reaches eye
                    volLight *= exp(-deltaLineToEyeLength * cb_vls_absorbptionCoefficient_toEye);

                    // Accumulate light
                    volumetricFogCol += volLight;

                    rayPos += rayStep;
                }
            }
        }
    }
    float3 col = volumetricFogCol * cb_vls_pointlight_fogIntensity;
    return float4(col, 1.0f);
}