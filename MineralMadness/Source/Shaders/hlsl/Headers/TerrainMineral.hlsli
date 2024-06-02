#include "Common.hlsli"
#include "Math.hlsli"

#ifndef __TERRAIN_MINERAL_HLSLI__
#define __TERRAIN_MINERAL_HLSLI__

struct TerrainMineralProperties
{
	float3 color;
	float depthRadiance;
	int sampleSteps;
	float voronoi_gridResolution;
	int voronoi_level;
	float voronoi_scale;
	float voronoi_degree;
	float voronoi_power;
	float2 padding;
};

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
	float cos_rad = cos(rad);
	float sin_rad = sin(rad);
	float3x3 m = float3x3(
		cos_rad, -cos_rad * sin_rad, sin_rad * sin_rad,
		sin_rad, cos_rad * cos_rad, -cos_rad * sin_rad,
		0., sin_rad, cos_rad);
	m *= scale;

	// precalculate the m*m for perfromance
	for (int i = 0; i < level - 1; i++) {
		uvw = mul(uvw, m); //each iteration gets rotated and scaled one addional time
		c = min(c, sphereGrid(uvw)); // blending the voronoi with    
	}

	return sqrt(c); //sqrt for center distance, 1.5 for 0-1 range
}
float sampleVoronoi(float3 pos, TerrainMineralProperties properties) {
	float gridRes = properties.voronoi_gridResolution; //Hex Grid Size
	int level = properties.voronoi_level; //number of point grids, should be above 1. 

	// mouse controls
	float scale = properties.voronoi_scale; //default values for preview
	float degree = properties.voronoi_degree; // default values for preview

	//UV needs to be offset by a large vector from the 0,0, and avoiding 120/90/60 ... deg
	float3 uvw = pos * gridRes;

	float vor = cellTiling3D(uvw, degree, scale, level); // generating cell Tilling 
	vor = pow(vor, properties.voronoi_power);
	return vor;
}


#endif // __TERRAIN_MINERAL_HLSLI__