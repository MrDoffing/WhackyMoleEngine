#include "Headers/Common.hlsli"
#include "Headers/Math.hlsli"
#include "Headers/LightRendering.hlsli"

struct DeferredViews
{
    float4 finalColor : SV_TARGET0;
    float4 albedo : SV_TARGET1;
    float4 vnormal : SV_TARGET2;
    float4 roughness : SV_TARGET3;
    float4 metallicness : SV_TARGET4;
    float4 emission : SV_TARGET5;
    float4 vposition : SV_TARGET6;
};

struct v2p
{
    float4 hPos : SV_Position;
    float4 vPos : VIEW_POSITION;
    float2 uv : TEXCOORD;
    float3 vNormal : NORMAL;
    float4 color : DIFFUSE; // Not actually used currently, this is the color baked in to the model vertices. Usually white.
    float roughness : ROUGHNESS;
    float metallicness : METALLICNESS;
    float localHeight : LOCALHEIGHT;

};

cbuffer screenSize : register(b0)
{
    float4 cb_screenSizes;
}
cbuffer camProps : register(b1)
{
    CameraProperties cb_camProps;
};
cbuffer objectBuffer : register(b2)
{
    float4 cb_topColor;
    float4 cb_bottomColor;
    float4 cb_shineColor;
    float4 cb_refracSetting; // uv multiplier, sampleColorMultiplier, 
}
cbuffer VolymetricLightSettings : register(b3)
{
    VolymetricLightSettings cb_vls;
};
cbuffer ProjectionProperties : register(b4)
{
    FrustumProperties cb_frustum;
};
cbuffer globalBuffer : register(b13)
{
    GlobalBuffer cb_global;
}
Texture2D tex_maps[2] : register(t0); // 0: summarise color, 1: small depth
Texture2D tex_crystalMap : register(t4); // crystal normal map
SamplerState smp : register(s0);

float4 colorOld(v2p ip)
{
    float2 uv = ip.hPos.xy / cb_screenSizes.xy; // Get screen uv
    float3 uvBump = tex_crystalMap.Sample(smp, ip.uv * 2).xyz * 2 - 0.5; // Sample from normal map
    uvBump = normalize(uvBump) * cb_refracSetting.x;
    if (ip.vPos.z < linearizeDepth(tex_maps[1].Sample(smp, uv + uvBump.xy).x, cb_frustum))  // if sample offset is behind origin, it's safe to use
        uv += uvBump.xy;
    
    float3 color = tex_maps[0].Sample(smp, uv).xyz * 2;
    float3 modelColor = cb_topColor.xyz * ip.color.xyz * 1.65f;
    float lerpValue = dot(normalize(-ip.vPos.xyz), normalMapping(ip.vNormal.xyz, normalize(uvBump)));
    color = lerp(modelColor, lerp(modelColor * color, color, 0.2f), lerpValue * lerpValue * 0.75f);
    color *= exp(-length(ip.vPos.xyz) * cb_vls.absorbptionCoefficient_toEye);
    
    return float4(color, 1.f);
}

// adds 2:nd color
float4 colorNew(v2p ip)
{
    
    float2 uv = ip.hPos.xy / cb_screenSizes.xy; // Get screen uv
    float3 uvBump = tex_crystalMap.Sample(smp, ip.uv * 2).xyz * 2 - 0.5; // Sample from normal map
    float alpha = tex_crystalMap.Sample(smp, ip.uv * 2).w * 1.f;
    uvBump = normalize(uvBump) * cb_refracSetting.x;
    if (ip.vPos.z < linearizeDepth(tex_maps[1].Sample(smp, uv + uvBump.xy).x, cb_frustum))  // if sample offset is behind origin, it's safe to use
        uv += uvBump.xy;
    
    float3 refractionColor = tex_maps[0].Sample(smp, uv).xyz;
        
    const float generalMineralHeight = 0.15f; // 0.15f
    float modeColorInterpolationValue = saturate(ip.localHeight / generalMineralHeight);
    //modeColorInterpolationValue = stepify(modeColorInterpolationValue, 4);
    float3 compColor = ComplementaryColor(cb_topColor.xyz);
    
    float3 modelColor = ip.color.xyz * 1.f;
    modelColor *= lerp(cb_topColor.xyz, compColor, 1 - modeColorInterpolationValue);
    
    
    // add to modelcolor with fake phong lighting
    PointLight light;
    light.position = ip.vPos.xyz + float3(0.f, 0.f, .1f) * uvBump * 0.1;
    light.radius = 0.f;
    light.color = float3(1.f, 1.f, 1.f) * 0.9f;
    light.intensity = 1.f;
    
    // TODO replace with reflection-ish effect
    float3 reflectionColor = 0 * lighting_PBR_pointLight(light, ip.vPos.xyz, ip.vNormal, modelColor, 0.5f, 0.5f) + alpha * alpha * alpha * alpha / 4;
    
    
    // combine refraction and local color
    float lerpValue = dot(normalize(-ip.vPos.xyz), normalMapping(ip.vNormal.xyz, normalize(uvBump)));
    float3 color = lerp(modelColor, lerp(modelColor * refractionColor, refractionColor, 0.2f), lerpValue * lerpValue * 0.95f * (1 -
    alpha * 1));
    color *= exp(-length(ip.vPos.xyz) * cb_vls.absorbptionCoefficient_toEye);
    
    return saturate(float4(color + reflectionColor, 1.f) * 1.2f);
}

float4 MineralTest(v2p ip)
{
    //The color we get in
    float3 TopColor = cb_topColor.xyz;
    float3 BottomColor = cb_bottomColor.xyz;
    float3 ShineColor = cb_shineColor.xyz;
    
    //Step 1: Set gradient based on mineral hight
    const float generalMineralHeight = 0.25f; //actual hight is 0.15, but it looks better it if's taller
    float GradientHightValue = saturate(ip.localHeight / generalMineralHeight);
    TopColor *= lerp(TopColor, cb_bottomColor.xyz, 1 - GradientHightValue);

    //Step 2: create reflextion based on camera angle
    float3 shineValue = dot(ip.vNormal, cb_camProps.forward.xyz);
    float3 shineColor = lerp(cb_shineColor.xyz, cb_bottomColor.xyz, shineValue);
    //Blender does something called "soft light" I do not know how to do this, this is the best i got
    shineValue *= shineColor * 0.1f;
    TopColor += shineValue;
    
    //Step 3: Voroni texture for color variation and shatter effect
    //float noise = cellTiling3D(ip.uv,);
    const float degree = 33.; // default values for preview
    const int level = 5;
    float rockScale = 0.5f; // Scale of the rock pattern
    float3 scaledPos = ip.vPos.xyz; //should maybe be world position
    float noise = cellTiling3D(scaledPos * rockScale, degree, level);
    
    //Step 4: Lineart? Maybe that special corner function?

    
    //Step 5: Voroni texture but cracks based on camera angle
    
    //Step 6: Ambient Color (can propably skip)
    
    //Step 7: Reflections
    float3 reflectionValue = saturate(dot(ip.vNormal, cb_camProps.forward.xyz)) * 10.0f;
    float4 white = float4(1.0f, 1.0f, 1.0f, 1.0f);
    float4 black = float4(0.0f, 0.0f, 0.0f, 1.0f);
    
    float t = 1.0f;
    /*
    float4[5] colors = {black, white, black, white, black};
    float4[4]

        stops = {
        };
    float4 reflection = ColorRampConstantValue();
    */
    
    //TopColor = TopColor - TestColor;
    /*
    vec2 local_uv = (SCREEN_UV * 2.0 - 1.0) * NODE_POSITION_CLIP.w - NODE_POSITION_CLIP.xy;
	
	// Adjust for aspect ratio and FOV
	local_uv.x *= VIEWPORT_SIZE.x / VIEWPORT_SIZE.y;
	local_uv *= -1.0 / PROJECTION_MATRIX[1][1];
	
	ALBEDO = texture(image, local_uv * tiling + 0.5 + offset).rgb;
    */
    
    float3 mediumTest = float3(ip.localHeight, ip.localHeight, ip.localHeight);
    float3 bigTest = float3(-reflectionValue.z, 0.0f, 0.0f);
    
    
    return float4(bigTest, 1.f);
}

DeferredViews main(v2p ip)
{
    DeferredViews output;
        
    //output.finalColor = colorNew(ip);
    //output.finalColor = colorOld(ip); 
    output.finalColor = MineralTest(ip);
    
    return output;
}