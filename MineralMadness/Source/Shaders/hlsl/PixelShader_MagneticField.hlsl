#include "Headers/Common.hlsli"

struct v2p
{
    float4 hPos : SV_Position;
    float3 vNormal : NORMAL;
};

float4 main(v2p ip) : SV_Target
{
    // calc fresnel
    float factor = 1.0 - abs(ip.vNormal.z);   // maybe works?? prolly not
    
    // multi with color
    float3 color = float3(0.8f, 0.8f, 1.0f) * factor;
    
    // transparency
    // todo: dither
    //if (factor < 0.5) clip(-1);
    clip(factor - 0.25f);
       
	return float4(color, 1.0f);  
}