struct input
{
    float3 pos : POSITION;
    float3 norm : NORMAL;

};

struct inputMat
{
    float3 color : COLOR;
    float roughness : ROUGHNESS;
    float metallicness : METALLICNESS;
    //float4 voxelComponents : VOXELCOMPONENT;
};


struct v2p
{
    float4 hPos : SV_Position;
    float4 vPos : VIEW_POSITION;
    float3 vNormal : NORMAL;
    float3 color : COLOR0;
    float roughness : ROUGHNESS;
    float metallicness : METALLICNESS;
    float4 wPos : WORLD_POSITION;
    float3 wNormal : WORLD_NORMAL;
    float drawMoss : DRAWMOSS;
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
    float4 cb_colorFloor[4];
    float4 cb_colorWall[4];
    float4 cb_colorCeil[4];
    float2 cb_colorLimits;
    float cb_terrainHightInv;
    float cb_padding;
    
    float4 cb_diggHoles[20];
}

float easeInCubic(float x)
{
    return x * x;
}

float easeOutCubic(float x)
{
    return 1 - pow(1 - x, 3);
}

float pointInSphere(float3 p, float3 sphereCenter, float sphereRadius)
{
    // Calculate the distance from the point to the center of the sphere
    float distanceToCenter = length(p - sphereCenter);

    // Check if the point is within the sphere
    if (distanceToCenter > sphereRadius)
    {
        // Point is outside the sphere
        return 1.0;
    }

    // Compute the normalized distance to the border
    float normalizedDistance = distanceToCenter / sphereRadius;

    return normalizedDistance;
}

float stepify(float value, int steps)
{
    value = steps * value;
    value = round(value);
    value /= steps;
    return value;
}

v2p main(input ip, inputMat ipM)
{
    v2p output;
    
    output.wPos = mul(float4(ip.pos, 1), cb_worldMatrix); // world space
    output.wNormal = mul(float4(ip.norm, 0), cb_worldInvTransMatrix).xyz; // world space
    output.color = ipM.color;
    output.roughness = ipM.roughness;
    output.metallicness = ipM.metallicness;

    //// set color while position and normal is in worldSpace
    //int colorIndex = 3 - floor(output.vPos.y * cb_terrainHightInv * 4);
    //float angle = dot(float3(0, 1, 0), output.vNormal);
    //if (angle > cb_colorLimits.x)
    //{
    //    output.color = cb_colorFloor[colorIndex].xyz;
    //}
    //else if (angle > cb_colorLimits.y)
    //{
    //    float inter = (angle - cb_colorLimits.y) / (cb_colorLimits.x - cb_colorLimits.y);
    //    if (inter < 0.5f)
    //        output.color = lerp(cb_colorCeil[colorIndex], cb_colorWall[colorIndex], easeInCubic(inter * 2)).xyz;
    //    else
    //        output.color = lerp(cb_colorWall[colorIndex], cb_colorFloor[colorIndex], easeInCubic(inter * 2 - 1)).xyz;
    //        
    //    //output.color = cb_colorWall,xyz;  // without interpolating
    //}
    //else
    //{
    //    output.color = cb_colorCeil[colorIndex].xyz;
    //}
    
    
    output.vPos = mul(output.wPos, cb_viewMatrix); // view space
    output.hPos = mul(output.vPos, cb_projMatrix); // homogenous space
    
    output.vNormal = mul(float4(output.wNormal, 0), cb_viewMatrix).xyz; // view space
    output.vNormal = normalize(output.vNormal);
    
    float drawMoss = 1.f;
    for (int i = 0; i < 20; i++)
    {
        if (cb_diggHoles[i].w == 0)
            continue;
        
        float v = pointInSphere(output.wPos.xyz, cb_diggHoles[i].xyz, cb_diggHoles[i].w);
        v = pow(v, 3);        

        drawMoss = min(drawMoss, v);
    }
    output.drawMoss = drawMoss;
    
    //output.color += ipM.voxelComponents.w;
    
    return output;
}
