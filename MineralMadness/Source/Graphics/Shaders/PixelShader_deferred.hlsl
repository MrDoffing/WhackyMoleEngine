#define LIGHT_DIR normalize(float3(-1, -1, -1));

cbuffer ClientSize : register(b0) {
	float4 cb_size;
};

Texture2D tex_maps[5] : register(t0);
SamplerState smp;

float4 main(float4 hpos : SV_POSITION) : SV_TARGET
{
	float2 uv = hpos.xy / cb_size.xy;

	// deferred maps
	float3 albedo = tex_maps[0].Sample(smp, uv).xyz;
	float3 normal = tex_maps[1].Sample(smp, uv).xyz;
	float specularIntensity = tex_maps[2].Sample(smp, uv).x;
	float3 vpos = tex_maps[3].Sample(smp, uv).xyz;
	float4 refraction = tex_maps[4].Sample(smp, uv);

	float3 toLight = -LIGHT_DIR;
	float3 toCam = -vpos;

	// ambient
	float3 ambientColor = float3(1.f, 1.f, 1.f);
	float ambientFactor = 0.2f;

	// diffuse
	float3 diffuseColor = float3(1.f, 1.f, 1.f);
	float diffuseFactor = max(dot(toLight, normal), 0);

	// specular
	float3 specularColor = float3(1.f, 1.f, 1.f);
	float3 reflectedLight = normalize(reflect(toLight, normal));
	float3 specularFactor = max(dot(reflectedLight, toCam), 0.0f);
	specularFactor = pow(specularFactor, specularIntensity * 10.0f);

	// lighting
	float3 col = albedo * ambientColor * ambientFactor; // ambient
	col += albedo * diffuseColor * diffuseFactor; // diffuse
	col += specularColor * specularFactor; //specular
	return float4(col, 1.0f);
}