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
cbuffer ProjectionProperties : register(b5)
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

Texture2D tex_view : register(t0);
Texture2D tex_shadow : register(t11);
SamplerState smp : register(s0);

#define HalfPI 1.570796327f
#define SHADOW_BIAS 0.00f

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

float linearizeDepth(float depth)
{
    float n = cb_nearPlane; // camera z near
    float f = cb_farPlane; // camera z far    
    return (f * n) / (f + depth * (n - f));
}

float planeIntersection(float3 rayPos, float3 rayDir, float3 planePos, float3 planeDir)
{
    float nl = dot(planeDir, rayDir);
    float t = 0;
    if (nl != 0)
        t = dot(planePos - rayPos, planeDir) / nl;
    return t;
}

bool coneIntersection(float3 rayPos, float3 rayDir, float3 conePos, float3 coneDir, float coneAngle, out float2 t)
{
    bool intersection = false;
    t = 0;
    float cos2a = pow(cos(coneAngle), 2);
    float3 CO = rayPos - conePos;
    
    float a = pow(dot(rayDir, coneDir), 2) - cos2a;
    float b = 2 * (dot(rayDir, coneDir) * dot(CO, coneDir) - dot(rayDir, CO) * cos2a);
    float c = pow(dot(CO, coneDir), 2) - dot(CO, CO) * cos2a;
    float delta = b * b - 4 * a * c;
    if (delta > 0) // if ray intersection
    {
        float sqrtDelta = sqrt(delta);
        float t1 = (-b - sqrtDelta) / (2 * a);
        float t2 = (-b + sqrtDelta) / (2 * a);
        t = float2(t1, t2);
        intersection = true; // hit
    }
    return intersection;
}

bool spotlightIntersection(float3 rayPos, float3 rayDir, float3 conePos, float3 coneDir, float coneAngle, float coneRadius, out float2 t)
{
    bool intersected = false;
    t = float2(0, 0);
    float2 coneT = float2(0, 0);
    if (coneIntersection(rayPos, rayDir, conePos, coneDir, coneAngle, coneT))
    {
        intersected = true;
        float ctmin = min(coneT.x, coneT.y);
        float ctmax = max(coneT.x, coneT.y);
        bool ctminValid = (dot(rayPos + ctmin * rayDir - conePos, coneDir) > 0) && (dot(rayPos + ctmin * rayDir - conePos, coneDir) < coneRadius); // t is within cone
        bool ctmaxValid = (dot(rayPos + ctmax * rayDir - conePos, coneDir) > 0) && (dot(rayPos + ctmax * rayDir - conePos, coneDir) < coneRadius); // t is within cone
        if (ctminValid && ctmaxValid) // if both are valid then ray cannot intersect plane
        {
            if (ctmin > 0)
                t = float2(ctmin, ctmax); // both points infront
            else if (ctmax > 0)
                t = float2(0, ctmax); // points inbetween
            else
                intersected = false; // both points behind
        }
        else if (ctminValid || ctmaxValid) // if only one is valid then ray must intersect plane
        {
            float planeT = planeIntersection(rayPos, rayDir, conePos + coneDir * coneRadius, coneDir);
            float validCT = (ctminValid ? ctmin : ctmax);
            ctmin = min(validCT, planeT);
            ctmax = max(validCT, planeT);
            if (ctmin > 0)
                t = float2(ctmin, ctmax); // both points infront
            else if (ctmax > 0)
                t = float2(0, ctmax); // points inbetween
            else
                intersected = false; // both points behind
        }
    }
    return intersected;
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

float calcLightFactor(float3 position, Spotlight light)
{
    float p_angle = acos(dot(normalize(position - light.position), light.direction));
    float distanceFactor = saturate(length(position - light.position) / light.radius);
    distanceFactor = 1 - sqrt(sin(distanceFactor * HalfPI)); // light falloff (attenuation)
    float falloffFactor = 1 - pow(abs(p_angle / light.angle), light.falloffPower * 0.5f); // smooth light
    return distanceFactor * falloffFactor;
}

float3 RayMarchFog(float3 p1, float3 p2, int samples, Spotlight light)
{
    float width = length(p2 - p1);
    float3 rayStep = (p2 - p1) / samples;
    float stepLength = length(rayStep);
    float3 rayPos = p1;
    float3 inScatteredLight = 0;
    [unroll(9)]
    for (int j = 0; j < samples; j++)
    {
        bool visible = sampleInLight(rayPos, light);
        if (visible)
        {
            float p_angle = acos(dot(normalize(rayPos - light.position), light.direction));
            //float angleFalloff = saturate(1 - pow(abs(p_angle / light.angle), light.falloffPower)); // smooth light
            float angleFalloff = saturate(1 - pow(abs(p_angle / light.angle), 2)); // smooth light

            //float distanceToRayPoint = length(rayPos);
            //float lightDistNorm = saturate(length(light.position - rayPos) / light.radius);
            //float scatteringPropNorm = distanceToRayPoint * cb_vls_scatteringDeltaDistance / light.radius;
            //        
            //float3 volLight = light.color * light.intensity;
            //volLight *= exp(-lightDistNorm * cb_vls_spotlight_absorbptionCoefficient) * (1 - lightDistNorm); // amount that reaches ray point
            //volLight *= 1.f - exp(-scatteringPropNorm * cb_vls_spotlight_absorbptionCoefficient) * (1 - scatteringPropNorm); // amount that scatters from fog
            //volLight *= exp(-distanceToRayPoint * cb_vls_absorbptionCoefficient_toEye); // amount that reaches eye
            //inScatteredLight += volLight * stepLength * angleFalloff;

            float distToLight = length(light.position - rayPos);
            float3 volLight = lightRadiance_limitedSquared(distToLight, light.intensity, light.color);
            volLight *= exp(-length(rayPos) * cb_vls_absorbptionCoefficient_toEye); // amount that reaches eye
            inScatteredLight += volLight * stepLength * angleFalloff;
        }
        rayPos += rayStep;
    }
    return inScatteredLight;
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
    if (spotlightIntersection(rayPos, rayDir, light.position, light.direction, light.angle, light.radius, t))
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
            int samples = cb_vls_spotlight_samples;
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