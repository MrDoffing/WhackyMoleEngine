#include "Headers/Common.hlsli"
#include "Headers/Math.hlsli"

struct v2p
{
    float4 hPos : SV_Position;
    float3 vNormal : NORMAL;
    float visibility : VISIBILITY;
};

cbuffer global : register(b13)
{
    GlobalBuffer cb_global;
}

float4 main(v2p ip) : SV_Target
{
    // calc fresnel-ish
    float factor = 1.0 - abs(ip.visibility); // maybe works?? prolly not
    float3 pos = ip.hPos.xyz * 4.f + cb_global.time * 0.05;
    factor -= pow(smoothNoise(pos), 2); 
    
    float3 color = float3(0.45f, 0.4f, 0.7f);
    
    // transparency
    // todo: dither
    //if (factor < 0.5) clip(-1);
        // Screen position (for dithering)
    //ip.hPos.xy;
    int2 screenSize = int2(1980, 1080);
    int2 screenPos = int2(ip.hPos.xy /** screenSize*/); // screenSize should be the resolution of your screen
    clip(dither(screenPos, factor));
    //clip(-1);
    //return float4(ip.hPos.xy, 0, 1.0f);
    return float4(color, 1.0f);
}