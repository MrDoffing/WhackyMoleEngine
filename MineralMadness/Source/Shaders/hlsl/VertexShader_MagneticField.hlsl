#include "Headers/Common.hlsli"

struct VertexInput
{
    float3 pos : POSITION;
    float2 uv : TEXCOORD;
    float3 norm : NORMAL;
};

struct materialColor
{
    float4 color : DIFFUSE;
    float roughness : ROUGHNESS;
    float metallicness : METALLICNESS;
    float4 emission : EMISSION;
};

struct PerInstance
{
    float4x4 worldMatrix : WORLD;
    float4x4 invTraWorldMatrix : INVTRAWORLD;
    float3 color : COLOR;
};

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

cbuffer camProps : register(b0)
{
    CameraProperties cb_camProps;
};

cbuffer camBuffer : register(b1)
{
    CameraMatrices cb_camMatrices;
};

cbuffer global : register(b13)
{
    GlobalBuffer cb_global;
}

float3 ExtractScale(float4x4 worldMatrix)
{
    // Extract the scale from the X, Y, and Z axes of the world matrix
    float3 scale;
    scale.x = length(worldMatrix[0].xyz);
    //scale.y = length(worldMatrix[1].xyz);
    //scale.z = length(worldMatrix[2].xyz);
    
    return scale;
}

v2p main(VertexInput ip, materialColor ipMat, PerInstance instanceData)
{
    v2p output;
    output.hPos = mul(float4(ip.pos, 1), instanceData.worldMatrix); // world space
    output.wPos = output.hPos.xyz;
    output.hPos = mul(output.hPos, cb_camMatrices.viewMatrix); // view space
    output.hPos = mul(output.hPos, cb_camMatrices.projMatrix);
    
    output.vNormal = mul(float4(ip.norm, 0), instanceData.invTraWorldMatrix).xyz; // world space
    float3 worldNormal = output.vNormal;
    output.vNormal = mul(float4(output.vNormal, 0), cb_camMatrices.viewMatrix).xyz; // view space
    output.vNormal = normalize(output.vNormal.xyz);
    
    float4 objPos = float4(0, 0, 0, 1);
    objPos = mul(objPos, instanceData.worldMatrix); // world space
    output.objPos = objPos.xyz;
    
    float3 toPoint = output.wPos - cb_camProps.position.xyz;
    toPoint = normalize(toPoint);
    worldNormal = normalize(worldNormal);
    output.toCamera = -toPoint;
    output.visibility = dot(worldNormal, toPoint);
    
    // todo: color and stuff?
    output.color = instanceData.color;
    
    output.scale = ExtractScale(instanceData.worldMatrix).x;    
    return output;
}