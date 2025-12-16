struct v2p
{
    float4 hPos : SV_Position;
    float4 vPos : VIEW_POSITION;
    float2 uv : TEXCOORD;
    float3 vNormal : NORMAL;
    float4 color : DIFFUSE;
    float roughness : ROUGHNESS;
    float metallicness : METALLICNESS;
    float4 emission : EMISSION;
};

cbuffer ScanningProperties : register(b1)
{
    float3 cb_origin;
    float cb_timer;
    float4 cb_colorFront;
    float4 cb_colorSide;
    float cb_radiusMax;
    float cb_radiusMid;
    float cb_radiusMin;
    float cb_transparency;
}

float4 main(v2p ip) : SV_TARGET
{
    float3 toOrigin = cb_origin.xyz - ip.vPos.xyz;
    float distanceToOrigin = length(toOrigin);
    toOrigin /= distanceToOrigin;

    float rmin = cb_radiusMin;
    float rmid = cb_radiusMid;
    float rmax = cb_radiusMax;
    float distanceFactor = 0;
    if (distanceToOrigin < rmin || distanceToOrigin > rmax)
        clip(-1); // ignore fragment
    else if (distanceToOrigin < rmid) // between rmin and rmid
        distanceFactor = saturate((distanceToOrigin - rmin) / (rmid - rmin));
    else if (distanceToOrigin < rmax) // between rmid and rmax
        distanceFactor = 1 - saturate((distanceToOrigin - rmid) / (rmax - rmid));

    float3 colorFront = float3(0.2, 0, 0) + ip.color.xyz; // todo: ip.color.xyz is for Player. change that to cb
    float3 colorSide = float3(0.6, 0.2, 0) + ip.color.xyz;
    float diffuse = saturate(dot(ip.vNormal, toOrigin));
    float3 color = colorFront * diffuse + colorSide * (1 - diffuse);
	
    color *= distanceFactor * cb_transparency;

	// apply pulse effect
    float pulseDistance = 7.f;
    float pulseSpeed = 5.f;
    float pulse = ((-distanceToOrigin + cb_timer * pulseSpeed) % pulseDistance) / pulseDistance;
    float pulseThrehold = 0.25f;
    float pulseIntensity = 0.4f;
    if (pulse < pulseThrehold)
    {
        float f = (0.5f - 0.5f * cos(3.1415f * 2 * pulse / pulseThrehold));
        f = f * pulseIntensity + 1;
        color *= f;
    }

    return float4(color, 1.0f);

	//DeferredViews views;
	//views.albedo = float4(ip.color.rgb * cb_color.rgb, 1); // todo: sample from texture
	//views.vnormal = float4(ip.vNormal, 1);
	//views.specular = float4(1, 1, 1, 5.f / 256.f); //ip.specular;
	//views.emission = float4(ip.emission.rgb, 1.f);
	//views.vposition = ip.vPos;

	//return views;
}