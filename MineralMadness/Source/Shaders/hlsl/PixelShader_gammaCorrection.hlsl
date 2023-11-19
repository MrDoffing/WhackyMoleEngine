struct v2p
{
    float4 posH : SV_POSITION;
    float2 uv : TEXCOORD;
};

Texture2D objTexture : TEXTURE: register(t0);
SamplerState objSamplerState : SAMPLER: register(s0);

cbuffer ClientSize : register(b0)
{
    float4 cb_screenSize;
};

float4 main(v2p input) : SV_TARGET
{
    // Get UV coordinates
    float2 texCoords = input.uv;

    // Get current pixel colour
    float3 tex_col = objTexture.Sample(objSamplerState, texCoords).rgb;

    // Invert monitor gamma
    float gamma = 2.2f; // monitor gamma (varies depending on monitor)
    float3 gammaCorrectedColor = pow(abs(tex_col), float3(1, 1, 1) * (1.f / gamma));

    return float4(gammaCorrectedColor, 1.f);
}