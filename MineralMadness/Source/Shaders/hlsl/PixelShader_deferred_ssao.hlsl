struct v2p
{
    float4 hPos : SV_POSITION;
    float2 uv : TEXCOORD;
};

cbuffer ClientSize : register(b0)
{
    float4 cb_size;
};
cbuffer ProjectionProperties : register(b4)
{
    float cb_fieldOfView;
    float cb_aspectRatio;
    float cb_nearPlane;
    float cb_farPlane;
};
cbuffer camMatrixBuffer : register(b2)
{
    float4x4 cb_viewMatrix;
    float4x4 cb_projMatrix;
    float4x4 cb_viewProjMatrix;
};

cbuffer SSAOBuffer : register(b3)
{
    float3 cb_kernels[16];
    float2 cb_noiseScale;
    float cb_nrKernels;
    float cb_radius;
}

Texture2D tex_maps[6] : register(t0);
Texture2D tex_ssao_random : register(t6);
SamplerState smp : register(s0);

float linearizeDepth(float2 uv)
{
    float n = cb_nearPlane; // camera z near
    float f = cb_farPlane; // camera z far
    float z = tex_maps[5].Sample(smp, uv).x;
    return (2.0 * n) / (f + n - z * (f - n));
}

float4 main(v2p ip) : SV_TARGET
{
    float2 uv = ip.uv;
    
    float3 normal = tex_maps[1].Sample(smp, uv * 10).xyz;
    normal = mul(float4(normal, 0.f), cb_viewMatrix).xyz;
    
    float3 origin = tex_maps[3].Sample(smp, uv).xyz; // worldPosition
    origin = mul(float4(origin, 1.f), cb_viewMatrix).xyz;
    
    // create change of basis matrix to transform the kernel's hemisphere. (Might be wrong order, tutorial is propably in gl
    float3 rvec = tex_ssao_random.Sample(smp, uv * cb_noiseScale).xyz * 2.f - 1.f;
    float3 tangent = normalize(rvec - normal * dot(rvec, normal));
    float3 bitangent = cross(normal, tangent);
        
    float3x3 tbn = float3x3(tangent, bitangent, normal);
    
    float occlusion = 0.f;
    for (int i = 0; i < cb_nrKernels; ++i)
    {
        //get sample position
        float3 sample = mul(cb_kernels[i], tbn);
        sample = sample * cb_radius + origin;
        
        // project sample position to screen coord
        float4 offset = float4(sample, 1.f);
        offset = mul(offset, cb_projMatrix);
        offset.xy /= offset.w;
        offset.xy = offset.xy * 0.5f + 0.5f;
        
        // get sample depth
        float sampleDepth = linearizeDepth(offset.xy);
        
        // range check & accumulate:
        float rangeCheck = abs(origin.z - sampleDepth) < cb_radius ? 1.f : 0.5f;
        occlusion += (sampleDepth <= sample.z ? 1.f : 0.f) * rangeCheck;
        

    }
        // normalize and invert occlusion
    occlusion = 1.f - (occlusion / cb_nrKernels);
    occlusion = linearizeDepth(uv);
    return float4(occlusion, occlusion, occlusion, 1.f);
}