struct input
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

#define MAX_BONE_COUNT 4
struct BoneData
{
    int boneIndex[MAX_BONE_COUNT] : BONEINDEX; //The bone ids of the bones affecting the vertex.
    float boneWeights[MAX_BONE_COUNT] : BONEWEIGHT; //The weights for the X bones 
};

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
#define MAX_BONE_MATRICES 64
cbuffer BoneMatricesBuffer : register(b2)
{
    float4x4 boneMatrices[MAX_BONE_MATRICES];
};

v2p main(input ip, materialColor mc, BoneData bd)
{
    v2p output;
    float4 finalPos = float4(0.f, 0.f, 0.f, 0.f);
    float4 finalNormal = float4(0.f, 0.f, 0.f, 0.f);
    float4x4 finalTransform = {{ 0, 0, 0, 0 },
                               { 0, 0, 0, 0 },
                               { 0, 0, 0, 0 },
                               { 0, 0, 0, 0 }};

    float boneWeightSum = 0;
    for (int i = 0; i < MAX_BONE_COUNT; i++)
    {
        if (bd.boneIndex[i] > -1)
        {
            finalTransform += boneMatrices[bd.boneIndex[i]] * bd.boneWeights[i];
            boneWeightSum += bd.boneWeights[i];
        }
    }
    finalTransform /= boneWeightSum; // normalize animation matrix from weights

    finalPos = mul(float4(ip.pos, 1.0f), finalTransform);
    finalNormal = mul(float4(ip.norm, 0.0f), finalTransform);

    output.vPos = mul(finalPos, cb_worldMatrix); // world space
    output.vPos = mul(output.vPos, cb_viewMatrix); // view space
    output.hPos = mul(output.vPos, cb_projMatrix);
    output.uv = ip.uv;
    output.vNormal = mul(finalNormal, cb_worldInvTransMatrix).xyz; // world space
    output.vNormal = mul(float4(output.vNormal, 0), cb_viewMatrix).xyz; // view space
    output.vNormal = normalize(output.vNormal.xyz);
    output.color = mc.color;
    output.roughness = mc.roughness;
    output.metallicness = mc.metallicness;
    output.emission = mc.emission;

    return output;
}