struct v2p
{
    float4 hPos : SV_POSITION;
    float2 uv : TEXCOORD;
};
cbuffer ProjectionProperties : register(b0)
{
    float3 cb_color;
    float cb_density;
    float cb_minDistance;
    float cb_maxThickness;
    float2 cb_padding;
};
cbuffer ProjectionProperties : register(b4)
{
    float cb_fieldOfView;
    float cb_aspectRatio;
    float cb_nearPlane;
    float cb_farPlane;
};

Texture2D tex_depth : register(t0);
SamplerState smp;

float linearizeDepth(float depth)
{
    float n = cb_nearPlane; // camera z near
    float f = cb_farPlane; // camera z far    
    return (f * n) / (f + depth * (n - f));
}

float4 main(v2p ip) : SV_TARGET
{
    float2 uv = ip.uv;

	// deferred maps
    float depth = tex_depth.Sample(smp, uv).x;
    depth = linearizeDepth(depth) * cb_density;
    depth = depth - cb_minDistance;
    depth = clamp(depth, 0, cb_maxThickness);
    float3 color = depth *depth* cb_color;
    return float4(color.xyz, 1.0f);
}