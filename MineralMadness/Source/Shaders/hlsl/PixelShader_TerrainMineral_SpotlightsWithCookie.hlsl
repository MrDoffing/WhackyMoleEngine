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
    float3 cb_padding;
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
cbuffer CameraProperties : register(b4)
{
    float4 cb_cam_position;
    float4 cb_cam_forward;
    float4 cb_cam_up;
    float4 cb_cam_right;
}
cbuffer TerrainMineralProperties : register(b5)
{
    float3 cb_tmp_color;
    float cb_tmp_depthRadiance;
    int cb_tmp_sampleSteps;
    float cb_tmp_voronoi_gridResolution;
    int cb_tmp_voronoi_level;
    float cb_tmp_voronoi_scale;
    float cb_tmp_voronoi_degree;
    float cb_tmp_voronoi_power;
    float2 cb_tmp_padding;
}

///* Deferred Textures
//* [0] Albedo, [1] Normal, [2] Roughness, [3] Metallicness, [4] Emission, [5] ViewPosition, [6] Refraction
//*/
//Texture2D tex_maps[7] : register(t0);
Texture2D tex_worldPosition : register(t0);
Texture2D tex_worldNormal : register(t1);
Texture2D tex_cookie : register(t2);
SamplerState smp : register(s0);

#define PI 3.14159265359f
#define HalfPI 1.570796327f

// Attentuation is an optimization of the attenuation func (1/x^2). Has limited range and brightness. Generally lower brightness.
// Note: Radius of light depends on light's intensity.
float3 lightRadiance_limitedSquared(float distanceToLight, float intensity, float3 color) {
    // Note: variable 'convertedLightIntensity' is also the range of the light.
    float convertedLightIntensity = pow(abs(intensity), 0.25f) * 3.1953f; // converts light intensity to approximate brightness of attenuation func 1/x^2.
    float attenuation = (1.0f - sqrt(sin(saturate(distanceToLight / convertedLightIntensity) * HalfPI))) * convertedLightIntensity; // linear limited attenuation, needs to be squared.
    float squaredAttenuation = attenuation * attenuation;
    float3 radiance = color * squaredAttenuation;
    return radiance;
}

float3 surfaceReflectionAtZeroIncidence(float3 albedo, float metallicness) {
    float3 F0 = float3(1, 1, 1) * 0.04f;
    return lerp(F0, albedo, float3(1, 1, 1) * metallicness);
}
float3 fresnelSchlick(float cosTheta, float3 F0)
{
    return F0 + (1.0f - F0) * pow(saturate(1.0f - cosTheta), 5.0f);
}
// Normal distribution function
float DistributionGGX(float3 normal, float3 halfwayVec, float roughness)
{
    float a = roughness * roughness;
    float a2 = a * a;
    float NdotH = max(dot(normal, halfwayVec), 0.0f);
    float NdotH2 = NdotH * NdotH;

    float num = a2;
    float denom = (NdotH2 * (a2 - 1.0f) + 1.0f);
    denom = PI * denom * denom;

    return num / denom;
}

float GeometrySchlickGGX(float NdotV, float roughness)
{
    float r = (roughness + 1.0f);
    float k = (r * r) / 8.0f;

    float num = NdotV;
    float denom = NdotV * (1.0f - k) + k;

    return num / denom;
}
// Geometry function
float GeometrySmith(float3 normal, float3 viewVec, float3 lightVec, float roughness)
{
    float NdotV = max(dot(normal, viewVec), 0.0f);
    float NdotL = max(dot(normal, lightVec), 0.0f);
    float ggx2 = GeometrySchlickGGX(NdotV, roughness);
    float ggx1 = GeometrySchlickGGX(NdotL, roughness);
    return ggx1 * ggx2;
}
float3 lighting_PBR(Spotlight light, float3 position, float3 normal, float3 albedo, float roughness, float metallicness) {
    float3 cameraPosition = float3(0, 0, 0);
    float3 lightVec = normalize(light.position.xyz - position); // L, wi (light vector)
    float3 viewVec = normalize(cameraPosition - position); // V, w0 (view vector) // <--- optimize out
    float3 halfwayVec = normalize(viewVec + lightVec); // H (halfway vector)
    float NdotL = max(dot(normal, lightVec), 0.0);
    float NdotV = max(dot(normal, viewVec), 0.0); // <--- optimize out
    float HdotV = max(dot(halfwayVec, viewVec), 0.0);

    // light radiance
    float angleToLight = acos(dot(-lightVec, light.direction));
    float falloffFactor = 1 - pow(abs(angleToLight / light.angle), light.falloffPower); // smooth light
    float distanceToLight = length(light.position.xyz - position);
    float3 radiance = lightRadiance_limitedSquared(distanceToLight, light.intensity, light.color) * falloffFactor;

    // cook-torrance brdf
    float NDF = DistributionGGX(normal, halfwayVec, roughness);
    float G = GeometrySmith(normal, viewVec, lightVec, roughness);
    float3 F0 = surfaceReflectionAtZeroIncidence(albedo, metallicness); // <--- optimize out
    float3 F = fresnelSchlick(HdotV, F0);

    float3 kS = F;
    float3 kD = float3(1, 1, 1) - kS;
    kD *= 1.0f - metallicness;

    float3 numerator = NDF * G * F;
    float denominator = 4.0f * NdotV * NdotL + 0.0001f;
    float3 specular = numerator / denominator;

    float3 outgoingRadiance = (kD * albedo / PI + specular) * radiance * NdotL;
    return outgoingRadiance;
}

// Credit: https://www.shadertoy.com/view/sscfRj
// creates a sphere grid of the squared distance to the center
float sphereGrid(float3 uv) {
    float3 squaregrid = frac(uv) - 0.5; //rectangular grid with center in the middle
    float spheregrid = dot(squaregrid, squaregrid); //squared distance form scenter
    return spheregrid;
}
// makes a tiling cell pattern
float cellTiling3D(float3 uvw, float degree, float scale, int level) {
    float c = sphereGrid(uvw); // first grid

    // choose a deg/scale and calculate it here desmos.com/calculator/refsu6mvlj
    float rad = (PI * degree) / 180.; //degree to radians   
    // This is rotation matrix X * Z, because symtery no 3. rot needed
    float3x3 m = float3x3(cos(rad), -cos(rad) * sin(rad), pow(sin(rad), 2.),
        sin(rad), pow(cos(rad), 2.), -cos(rad) * sin(rad),
        0., sin(rad), cos(rad));
    m *= scale;

    // precalculate the m*m for perfromance
    for (int i = 0; i < level - 1; i++) {
        uvw = mul(uvw, m); //each iteration gets rotated and scaled one addional time
        c = min(c, sphereGrid(uvw)); // blending the voronoi with    
    }

    return sqrt(c); //sqrt for center distance, 1.5 for 0-1 range
}
float sampleVoronoi(float3 pos) {
    float gridRes = cb_tmp_voronoi_gridResolution; //Hex Grid Size
    int level = cb_tmp_voronoi_level; //number of point grids, should be above 1. 

    // mouse controls
    float scale = cb_tmp_voronoi_scale; //default values for preview
    float degree = cb_tmp_voronoi_degree; // default values for preview

    //UV needs to be offset by a large vector from the 0,0, and avoiding 120/90/60 ... deg
    float3 uvw = pos * gridRes;

    float vor = cellTiling3D(uvw, degree, scale, level); // generating cell Tilling 
    vor = pow(vor, cb_tmp_voronoi_power);
    return vor;
}

float4 main(v2p ip) : SV_TARGET
{
    float2 uv = ip.hPos.xy / cb_size.xy;

    float3 wPos = tex_worldPosition.Sample(smp, uv).xyz;
    float3 wNormal = tex_worldNormal.Sample(smp, uv).xyz;

    float3 albedo = cb_tmp_color;
    float roughness = 0.5f;
    float metallicness = 0.0;

    float distToFrag = length(wPos.xyz - cb_cam_position.xyz);
    float3 toWorldFrag = (wPos.xyz - cb_cam_position.xyz) / distToFrag; // normalize

    float3 surfaceColor = float3(0, 0, 0);
    float3 depthColor = float3(0, 0, 0);
    for (int i = 0; i < cb_lightCount; i++)
    {
        Spotlight light = cb_lights[i];
        {
            float3 lightViewPos = mul(float4(wPos, 1), light.viewMat).xyz; // view position from light's perspective
            float2 cookieUV = lightViewPos.xy / lightViewPos.z; // normalize view position (depth = 1)
            cookieUV /= tan(light.angle); // map [-radius, radius] -> [-1, 1]
            cookieUV = cookieUV * 0.5f + 0.5f; // map [-1, 1] -> [0, 1]
            cookieUV.y = 1 - cookieUV.y; // flip Y
            float cookieFactor = tex_cookie.Sample(smp, cookieUV).x;

            float3 toLight = light.position - wPos;
            float distanceToLight = length(toLight);
            toLight /= distanceToLight;
            float angle = acos(dot(-toLight, light.direction));
            if (distanceToLight < light.radius && angle < light.angle) // skip light calculation if outside bounding sphere or if angle is greater than threshold
            {
                surfaceColor += lighting_PBR(light, wPos, wNormal, albedo, roughness, metallicness) * cookieFactor;
            }
        }

        int steps = cb_tmp_sampleSteps;
        float stepDist = 1.f / steps;
        float preVal = 0.f;
        [unroll(10)]
        for (int i = 0; i < steps; i++) {
            float3 samplePos = wPos + toWorldFrag * stepDist * i;
            float distToLight = length(samplePos - light.position);
            float3 toLight = (light.position - samplePos) / distToLight;
            float sampleAngle = acos(dot(-toLight, light.direction));
            if (distToLight < light.radius && sampleAngle < light.angle) {
                float falloffFactor = 1 - pow(abs(sampleAngle / light.angle), light.falloffPower); // smooth light
                float val = sampleVoronoi(samplePos);
                if (i != 0) {
                    float3 lightViewPos = mul(float4(samplePos, 1), light.viewMat).xyz; // view position from light's perspective
                    float2 cookieUV = lightViewPos.xy / lightViewPos.z; // normalize view position (depth = 1)
                    cookieUV /= tan(light.angle); // map [-radius, radius] -> [-1, 1]
                    cookieUV = cookieUV * 0.5f + 0.5f; // map [-1, 1] -> [0, 1]
                    cookieUV.y = 1 - cookieUV.y; // flip Y
                    float cookieFactor = tex_cookie.Sample(smp, cookieUV).x;

                    float area = (preVal + (val - preVal) * 0.5f) * stepDist;
                    float3 radiance = lightRadiance_limitedSquared(distToLight, light.intensity, light.color) * falloffFactor;
                    depthColor += area * cb_tmp_depthRadiance * radiance * albedo * cookieFactor;
                }
                preVal = val;
            }
        }
    }
    float3 color = float3(0, 0, 0);
    float viewAngleDot = saturate(dot(wNormal, -toWorldFrag));
    color = lerp(surfaceColor, depthColor, viewAngleDot);

    color *= exp(-distToFrag * cb_vls_absorbptionCoefficient_toEye);

    return float4(color, 1);
}