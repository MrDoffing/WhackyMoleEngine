struct v2p
{
    float4 hPos : SV_Position;
    float4 wPos : VIEW_POSITION;
    float3 normal : NORMAL;
};

cbuffer CameraProperties : register(b0)
{
    float4 cb_cam_position;
    float4 cb_cam_forward;
    float4 cb_cam_up;
    float4 cb_cam_right;
}
cbuffer ProjectionProperties : register(b4)
{
    float cb_fieldOfView;
    float cb_aspectRatio;
    float cb_nearPlane;
    float cb_farPlane;
};

cbuffer ScanningProperties : register(b1)
{
    float3 cb_origin;
    float cb_padding;
    float4 cb_colorFront;
    float4 cb_colorSide;
    float cb_radiusMax;
    float cb_radiusMid;
    float cb_radiusMin;
    float cb_transparency;
}

float linearizeDepth(float depth)
{
    float n = cb_nearPlane; // camera z near
    float f = cb_farPlane; // camera z far    
    return (f * n) / (f + depth * (n - f));
}

float4 main(v2p ip) : SV_TARGET
{
    float3 toOrigin = cb_origin.xyz - ip.wPos.xyz;
    float distanceToOrigin = length(toOrigin);
    toOrigin /= distanceToOrigin;
    
    float rmin = cb_radiusMin;
    float rmid = cb_radiusMid;
    float rmax = cb_radiusMax;
    float distanceFactor = 0;
    if (distanceToOrigin < rmin || distanceToOrigin > rmax)
        distanceFactor = 0;
    else if (distanceToOrigin < rmid) // between rmin and rmid
        distanceFactor = saturate((distanceToOrigin - rmin) / (rmid - rmin));
    else if (distanceToOrigin < rmax) // between rmid and rmax
        distanceFactor = 1 - saturate((distanceToOrigin - rmid) / (rmax - rmid));
    
    float diffuse = saturate(dot(ip.normal, toOrigin));
    float3 color = cb_colorFront.rgb * diffuse + cb_colorSide.rgb * (1 - diffuse);
    color *= distanceFactor * cb_transparency;
    
    return float4(color, 1.0f);
}