struct v2p
{
	float4 hPos : SV_POSITION;
	float2 uv : TEXCOORD;
};

cbuffer screenSize : register(b0)
{
	float4 cb_screenSizes;
}
cbuffer VolymetricLightSettings : register(b3)
{
	int cb_vls_pointlight_samples;
	int cb_vls_spotlight_samples;
	float cb_vls_pointlight_fogIntensity;
	float cb_vls_spotlight_fogIntensity;
	float cb_vls_absorbptionCoefficient_toEye;
	float cb_vls_pointlight_absorbptionCoefficient;
	float cb_vls_spotlight_absorbptionCoefficient;
	float cb_vls_scatteringDeltaDistance;
	float4 cb_vls_fogColor;
};
cbuffer CameraProperties : register(b4)
{
	float4 cb_cam_position;
	float4 cb_cam_forward;
	float4 cb_cam_up;
	float4 cb_cam_right;
}
cbuffer TerrainMineralProperties : register(b5)
{
	float3 cb_tmp_color;
	float cb_tmp_depthRadiance;
	int cb_tmp_sampleSteps;
	float cb_tmp_voronoi_gridResolution;
	int cb_tmp_voronoi_level;
	float cb_tmp_voronoi_scale;
	float cb_tmp_voronoi_degree;
	float cb_tmp_voronoi_power;
	float2 cb_tmp_padding;
}
cbuffer AmbientBuffer : register(b6)
{
	float4 cb_ambient; // xyz color, w factor
}

Texture2D tex_worldPosition : register(t0);
Texture2D tex_worldNormal : register(t1);
Texture2D tex_ambientOcclusion : register(t2);
SamplerState smp : register(s0);

#define PI 3.14159265359f

// Credit: https://www.shadertoy.com/view/sscfRj
// creates a sphere grid of the squared distance to the center
float sphereGrid(float3 uv) {
	float3 squaregrid = frac(uv) - 0.5; //rectangular grid with center in the middle
	float spheregrid = dot(squaregrid, squaregrid); //squared distance form scenter
	return spheregrid;
}
// makes a tiling cell pattern
float cellTiling3D(float3 uvw, float degree, float scale, int level) {
	float c = sphereGrid(uvw); // first grid

	// choose a deg/scale and calculate it here desmos.com/calculator/refsu6mvlj
	float rad = (PI * degree) / 180.; //degree to radians   
	// This is rotation matrix X * Z, because symtery no 3. rot needed
	float3x3 m = float3x3(cos(rad), -cos(rad) * sin(rad), pow(sin(rad), 2.),
		sin(rad), pow(cos(rad), 2.), -cos(rad) * sin(rad),
		0., sin(rad), cos(rad));
	m *= scale;

	// precalculate the m*m for perfromance
	for (int i = 0; i < level - 1; i++) {
		uvw = mul(uvw, m); //each iteration gets rotated and scaled one addional time
		c = min(c, sphereGrid(uvw)); // blending the voronoi with    
	}

	return sqrt(c); //sqrt for center distance, 1.5 for 0-1 range
}
float sampleVoronoi(float3 pos) {
	float gridRes = cb_tmp_voronoi_gridResolution; //Hex Grid Size
	int level = cb_tmp_voronoi_level; //number of point grids, should be above 1. 

	// mouse controls
	float scale = cb_tmp_voronoi_scale; //default values for preview
	float degree = cb_tmp_voronoi_degree; // default values for preview

	//UV needs to be offset by a large vector from the 0,0, and avoiding 120/90/60 ... deg
	float3 uvw = pos * gridRes;

	float vor = cellTiling3D(uvw, degree, scale, level); // generating cell Tilling 
	vor = pow(vor, cb_tmp_voronoi_power);
	return vor;
}

float4 main(v2p ip) : SV_TARGET
{
	float2 uv = ip.uv;
	float3 fragWorldPos = tex_worldPosition.Sample(smp, uv).xyz;
	float3 fragWorldNormal = tex_worldNormal.Sample(smp, uv).xyz;
	float ambientOcclusion = tex_ambientOcclusion.Sample(smp, uv).x;

	float3 color = float3(0, 0, 0);
	int steps = cb_tmp_sampleSteps;
	float stepDist = 1.f / steps;
	float acc = 0.f;
	float distToFrag = length(fragWorldPos.xyz - cb_cam_position.xyz);
	float3 toWorldFrag = normalize(fragWorldPos.xyz - cb_cam_position.xyz);
	float preVal = 0.f;
	for (int i = 0; i < steps; i++) {
		float3 samplePos = fragWorldPos + toWorldFrag * stepDist * i;
		float val = sampleVoronoi(samplePos);
		if (i != 0) {
			float area = (preVal + (val - preVal) * 0.5f) * stepDist;
			acc += area;
		}
		preVal = val;
	}

	float3 ambientFactor = cb_ambient.rgb * cb_ambient.w;
	float3 mineralColor = cb_tmp_color;
	float3 surfaceColor = mineralColor * ambientFactor * ambientOcclusion;
	float3 depthColor = mineralColor * ambientFactor * acc * cb_tmp_depthRadiance;

	float viewAngleDot = saturate(dot(fragWorldNormal, -toWorldFrag));
	color = lerp(surfaceColor, depthColor, viewAngleDot);

	color *= exp(-distToFrag * cb_vls_absorbptionCoefficient_toEye);

	return float4(color, 1.0f);
}