struct input
{
    float3 pos : POSITION;
    float3 norm : NORMAL;
};

struct v2p
{
    float4 hPos : SV_Position;
    float4 vPos : VIEW_POSITION;
    float3 vNormal : NORMAL;
    float3 color : COLOR0;
};

cbuffer matrixBuffer : register(b0)
{
    float4x4 cb_worldMatrix;
    float4x4 cb_worldInvTransMatrix;
};

cbuffer camBuffer : register(b1)
{
    float4x4 cb_viewMatrix;
    float4x4 cb_projMatrix;
    float4x4 cb_viewProjMatrix;
};
cbuffer terrainColor : register(b2)
{
    float4 cb_colorFloor;
    float4 cb_colorWall;
    float4 cb_colorCeil;
    float2 cb_colorLimits;
    float2 cb_padding;
}

float easeInCubic(float x)
{
    return x * x;
}

float easeOutCubic(float x)
{
    return 1 - pow(1 - x, 3);
}

v2p main(input ip)
{
    v2p output;
    output.vPos = mul(float4(ip.pos, 1), cb_worldMatrix); // world space
    output.vPos = mul(output.vPos, cb_viewMatrix); // view space
    output.hPos = mul(output.vPos, cb_projMatrix); // homogenous space
    
    output.vNormal = mul(float4(ip.norm, 0), cb_worldInvTransMatrix).xyz; // world space
    
    // set color while normal is in worldSpace
    float angle = dot(float3(0, 1, 0), output.vNormal);
    if (angle > cb_colorLimits.x)
    {
        output.color = cb_colorFloor.xyz;        
    }
    else if (angle > cb_colorLimits.y)
    {
        float inter = (angle - cb_colorLimits.y) / (cb_colorLimits.x - cb_colorLimits.y);
        if (inter < 0.5f)
            output.color = lerp(cb_colorCeil, cb_colorWall, easeInCubic(inter * 2)).xyz;
        else
            output.color = lerp(cb_colorWall, cb_colorFloor, easeInCubic(inter * 2 - 1)).xyz;
            
        //output.color = cb_colorWall,xyz;  // without interpolating
    }
    else
    {
        output.color = cb_colorCeil.xyz;
    }
    
    output.vNormal = mul(float4(output.vNormal, 0), cb_viewMatrix).xyz; // view space
    output.vNormal = normalize(output.vNormal);
    
    return output;
}
