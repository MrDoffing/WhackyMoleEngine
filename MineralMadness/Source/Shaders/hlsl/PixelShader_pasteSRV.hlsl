cbuffer ClientSize : register(b0) {
	float4 cb_size;
};

Texture2D tex : register(t0);
SamplerState smp;

float4 main(float4 hpos : SV_POSITION) : SV_TARGET
{
	float2 uv = hpos.xy / cb_size.xy;
	return tex.Sample(smp, uv).rgba;
}