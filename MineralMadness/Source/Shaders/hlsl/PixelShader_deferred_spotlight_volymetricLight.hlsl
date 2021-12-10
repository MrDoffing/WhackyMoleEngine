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
    float3 diffuseColor;
    float falloffPower;
    float3 specularColor;
    int useTexture;
    float4x4 viewMat;
};
cbuffer LightData : register(b2)
{
    int cb_lightCount;
    float3 cb_padding_LightData;
    Spotlight cb_lights[SPOTLIGHTBATCH_COUNT];
}

cbuffer VolymetricLightSettings : register(b3)
{
    int cb_volymetricSamples;
    float cb_fogIntensity;
    float2 cb_padding_VolymetricLightSettings;
};

Texture2D tex_maps[5] : register(t0);
SamplerState smp : register(s0);

#define HalfPI 1.570796327f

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

float4 main(v2p ip) : SV_TARGET
{
    float2 uv = ip.hPos.xy / cb_size.xy;
	// deferred maps
    //float3 albedo = tex_maps[0].Sample(smp, uv).xyz;
    //float3 vnormal = tex_maps[1].Sample(smp, uv).xyz;
    //float4 specular = tex_maps[2].Sample(smp, uv);
    //float4 emission = tex_maps[3].Sample(smp, uv);
    float3 vpos = tex_maps[4].Sample(smp, uv).xyz;
    //float refraction = tex_maps[4].Sample(smp, uv).x; // not used currently

    float3 toCam = normalize(-vpos.xyz);

    float3 col = float3(0, 0, 0);
    float volymetricLight = 0;
    for (int i = 0; i < cb_lightCount; i++)
    {
        Spotlight light = cb_lights[i];

        float2 t = float2(0, 0);
        if (spotlightIntersection(float3(0, 0, 0), -toCam, light.position, light.direction, light.angle, light.radius, t))
        {
            float depth = length(vpos); // t to background surface
            float tmin = min(t.x, t.y);
            float tmax = max(t.x, t.y);
            if (tmin < depth)
            {
                if (tmax > depth)
                    tmax = depth;
                float width = abs(tmax - tmin);
                
                float3 pBegin = -toCam * tmin;
                float3 pEnd = -toCam * tmax;
                int samples = cb_volymetricSamples;
                float fogSum = 0;
                for (int j = 0; j < samples; j++)
                {
                    float f = (float) j / (samples - 1);
                    float3 p = lerp(pBegin, pEnd, f);
                    float p_angle = acos(dot(normalize(p - light.position), light.direction));
                    float distanceFactor = saturate(length(p - light.position) / light.radius);
                    distanceFactor = 1 - sqrt(sin(distanceFactor * HalfPI)); // light falloff (attenuation)
                    float falloffFactor = 1 - pow(abs(p_angle / light.angle), light.falloffPower * 0.5f); // smooth light
                    fogSum += distanceFactor * falloffFactor;
                }
                fogSum /= samples; // average sample count
                fogSum *= width;
                fogSum *= cb_fogIntensity;
                float factor = 1 - 1 / (fogSum + 1);
                
                col += light.diffuseColor * factor;
                volymetricLight += factor;

            }
        }
    }

    return float4(col / volymetricLight, volymetricLight);
}