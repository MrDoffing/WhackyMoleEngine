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
    float4x4 cb_invProjMatrix;
};

cbuffer SSAOBuffer : register(b3)
{
    float4 cb_kernels[16];
    float2 cb_noiseScale;
    float cb_nrKernels;
    float cb_radius;
    float cb_radius2;
    float cb_ssaoIntensityMul;
    float cb_ssaoIntensityPow;
    float cb_ssaoApplyLimit;
};

Texture2D tex_maps[4] : register(t0); // normal=0, view=1, depth=2, smallDepth=3
Texture2D tex_ssao_random : register(t6);
SamplerState smp : register(s0);

float linearizeDepth(float depth)
{
    float n = cb_nearPlane; // camera z near
    float f = cb_farPlane; // camera z far    
    return (f * n) / (f + depth * (n - f));
}

// samples from the depth buffer and transforms it into linear depth, same as view space z.
// apparently MUCH quicker than samplig from the world pos texture
float getOcclusion(float radius, float3 origin, float3x3 tbn)
{
    float occlusion = 0;
    float rangeCheck;
    float3 sample;
    float4 offset;
    float2 changedUV;
    float supposedSamplePos;
    [unroll]
    for (int i = 0; i < cb_nrKernels; ++i)
    {
        // get sample
        sample = mul(cb_kernels[i].xyz, tbn);
        sample = sample * radius + origin;
        
        // project sample position to screen coord
        offset = float4(sample, 1.f);
        offset = mul(offset, cb_projMatrix);
        offset.xy /= offset.w;
        changedUV = float2(offset.x * 0.5f + 0.5f, 0.5f - (offset.y * 0.5f));
        
        // get supposed sample's view pos so radius works in the range check
        supposedSamplePos = tex_maps[3].Sample(smp, changedUV).x; 
        supposedSamplePos = linearizeDepth(supposedSamplePos);
        
        // range check & accumulate:
        rangeCheck = smoothstep(0, 1, radius / abs(origin.z - supposedSamplePos));
        occlusion += (supposedSamplePos <= sample.z ? 1.f : 0.f) * rangeCheck;
    }
    return occlusion;
}

float main(v2p ip) : SV_TARGET
{
    float2 uv = ip.uv;
    if (uv.x < cb_ssaoApplyLimit)
        return 1;
    float3 normal = tex_maps[0].Sample(smp, uv).xyz;
    float3 origin = tex_maps[1].Sample(smp, uv).xyz;
    
    // create change of basis matrix to transform the kernel's hemisphere. (Might be wrong order, tutorial is propably in gl
    float3 rvec = tex_ssao_random.Sample(smp, uv * cb_noiseScale).xyz;
    float3 tangent = normalize(rvec - normal * dot(rvec, normal));
    float3 bitangent = cross(normal, tangent);
    float3x3 tbn = float3x3(tangent, bitangent, normal);
    
    // get occlusion 
    float occlusion = 0.f;
    if (cb_radius > 0.f)
        occlusion += getOcclusion(cb_radius, origin, tbn);
    if (cb_radius2 > 0.f)
        occlusion += getOcclusion(cb_radius2, origin, tbn); // large scale
    
    // normalize and invert occlusion
    occlusion *= cb_ssaoIntensityMul;
    occlusion = 1.f - (occlusion / cb_nrKernels);
    occlusion = max(0, occlusion);
    occlusion = pow(occlusion, cb_ssaoIntensityPow);
    //float o = linearizeDepth(uv);
    //return o;
    
    return occlusion;
}