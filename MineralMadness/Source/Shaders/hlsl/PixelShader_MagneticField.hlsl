#include "Headers/Common.hlsli"
#include "Headers/Math.hlsli"

struct v2p
{
    float4 hPos : SV_Position;
    float3 objPos : OBJ_POS;
    float3 wPos : WPOSITION;
    float3 vNormal : NORMAL;
    float visibility : VISIBILITY;
    float3 color : COLOR;
    float3 toCamera : TOCAMERA;
    float scale : SCALE;    
};

cbuffer global : register(b13)
{
    GlobalBuffer cb_global;
}

float4 main(v2p ip, bool isFrontFace : SV_IsFrontFace) : SV_Target
{
    // calc fresnel-ish
    float visibilityFactor = 1.0 - abs(ip.visibility); 
    float3 pos = ip.wPos;

    // rotate along obj
    float3 diff = pos - ip.objPos;
    diff += diff / ip.scale; // normalize effect with scale
    pos += rotate3D(diff, ip.toCamera, cb_global.time);
    
    // add noise
    pos = pos * 5.f + cb_global.time * 1;
    visibilityFactor -= pow(smoothNoise(pos), 1);
    
    // increase visibility on backface, so looking from inside will see boundry.
    if (!isFrontFace)
        visibilityFactor = lerp(visibilityFactor, 1.f, 0.3);
    
    // transparency
    //int2 screenSize = int2(1980, 1080);   need? maybe todo?
    int2 screenPos = int2(ip.hPos.xy /** screenSize*/);
    clip(dither(screenPos, visibilityFactor));
                                                         
    
    // handle color
        // a bit darker in backface?
    float3 color = ip.color;
    if (!isFrontFace)
        color *= 0.2;
    
    return float4(color, 1.0f);
}