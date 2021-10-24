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
    float4 cb_kernels[16];
    float2 cb_noiseScale;
    float cb_nrKernels;
    float cb_radius;
    float cb_radius2;
    float cb_ssaoIntensityMul;
    float cb_ssaoIntensityPow;
    float padding;
};

Texture2D tex_maps[3] : register(t0); // normal=0, world=1, depth=2
Texture2D tex_ssao_random : register(t6);
SamplerState smp : register(s0);

float linearizeDepth(float2 uv)
{
    float n = cb_nearPlane; // camera z near
    float f = cb_farPlane; // camera z far
    float z = tex_maps[2].Sample(smp, uv).x;
    return (f * n) / (f + z * (n - f));

}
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
    for (int i = 0; i < cb_nrKernels; ++i)
    {
        // get sample
        sample = mul(cb_kernels[i].xyz, tbn);
        sample = sample * radius + origin;
        
        // project sample position to screen coord
        offset = float4(sample, 1.f);
        offset = mul(offset, cb_projMatrix);
        offset.xy /= offset.w;
        float2 changedUV = float2(offset.x * 0.5f + 0.5f, 0.5f - (offset.y * 0.5f));
        
        // get supposed sample's view pos so radius works in the range check
        float supposedSamplePos = tex_maps[2].Sample(smp, changedUV).x; // worldPosition
        supposedSamplePos = linearizeDepth(supposedSamplePos);
        
        // range check & accumulate:
        rangeCheck = smoothstep(0, 1, radius / abs(origin.z - supposedSamplePos));
        occlusion += (supposedSamplePos <= sample.z ? 1.f : 0.f) * rangeCheck;
    }
    return occlusion;
}

// samples depth from world position. just here as a perfomance comparison 
float old_getOcclusion(float radius, float3 origin, float3x3 tbn)
{
    float occlusion = 0;
    float rangeCheck;
    float3 sample;
    float4 offset;
    for (int i = 0; i < cb_nrKernels; ++i)
    {
        // get sample
        sample = mul(cb_kernels[i].xyz, tbn);
        sample = sample * radius + origin;
        
        // project sample position to screen coord
        offset = float4(sample, 1.f);
        offset = mul(offset, cb_projMatrix);
        offset.xy /= offset.w;
        float2 changedUV = float2(offset.x * 0.5f + 0.5f, 0.5f - (offset.y * 0.5f));
        
        // get supposed sample's view pos so radius works in the range check
        float3 supposedSamplePos = tex_maps[1].Sample(smp, changedUV).xyz; // worldPosition
        supposedSamplePos = mul(float4(supposedSamplePos, 1.f), cb_viewMatrix).xyz;

        // range check & accumulate:
        rangeCheck = smoothstep(0, 1, radius / abs(origin.z - supposedSamplePos.z));
        occlusion += (supposedSamplePos.z <= sample.z ? 1.f : 0.f) * rangeCheck;
    }
    return occlusion;
}

float4 main(v2p ip) : SV_TARGET
{
    if (cb_radius == 0)
        return float4(1, 1, 1, 1);
    float2 uv = ip.uv;
    float3 normal = tex_maps[0].Sample(smp, ip.uv).xyz;
    normal = mul(float4(normal, 0.f), cb_viewProjMatrix).xyz;
    
    float3 origin = tex_maps[1].Sample(smp, ip.uv).xyz; // worldPosition    //TODO: byt till view
    origin = mul(float4(origin, 1.f), cb_viewMatrix).xyz;

    // create change of basis matrix to transform the kernel's hemisphere. (Might be wrong order, tutorial is propably in gl
    float3 rvec = tex_ssao_random.Sample(smp, ip.uv * cb_noiseScale).xyz;
    float3 tangent = normalize(rvec - normal * dot(rvec, normal));
    float3 bitangent = cross(normal, tangent);
    float3x3 tbn = float3x3(tangent, bitangent, normal);
        
    // get occlusion 
    float occlusion  = getOcclusion(cb_radius, origin, tbn);
    float occlusion2 = getOcclusion(cb_radius2, origin, tbn); // large scale
    occlusion += occlusion2;
    
    // normalize and invert occlusion
    occlusion *= cb_ssaoIntensityMul;
    occlusion = 1.f - (occlusion / cb_nrKernels);
    occlusion = max(0, occlusion);
    occlusion = pow(occlusion, cb_ssaoIntensityPow);
    //float o = linearizeDepth(uv);
    //return float4(o, o, o, 1);
    
    

    
    return float4(occlusion, occlusion, occlusion, 1.f);
}