struct v2p
{
    float4 hPos : SV_POSITION;
    float2 uv : TEXCOORD;
};
cbuffer ProjectionProperties : register(b0)
{
    float4 cb_setting;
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
    depth = linearizeDepth(depth) * cb_setting.x;
    depth = depth - cb_setting.y;
    depth = min(depth, cb_setting.z);
    return float4(depth, depth, depth, 1.0f);
}