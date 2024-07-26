#ifndef __MATH_HLSLI__
#define __MATH_HLSLI__

#define E 2.71828182846
#define PI 3.14159265359f
#define HalfPI 1.570796327f

float3 normalMapping(float3 normal, float3 mappedNormal)
{
	// create change of basis matrix to transform the normal
	float3 tangent = normalize(mappedNormal - normal * dot(mappedNormal, normal));
	float3 bitangent = cross(normal, tangent);
	float3x3 tbn = float3x3(tangent, bitangent, normal);
	return mul(mappedNormal, tbn);
}

float map(float x, float min, float max, float newMin, float newMax) {
	float norm = (x - min) / (max - min);
	return newMin + norm * (newMax - newMin);
}

float gaussian(float x, float dev)
{
	float f1 = 1.f / (dev * sqrt(2 * PI));
	float f2 = -0.5f * pow(x / dev, 2);
	return f1 * pow(E, f2);
}

float pointInSphere(float3 p, float3 sphereCenter, float sphereRadius)
{
    // Calculate the distance from the point to the center of the sphere
    float distanceToCenter = length(p - sphereCenter);

    // Check if the point is within the sphere
    if (distanceToCenter > sphereRadius)
    {
        // Point is outside the sphere
        return 1.0;
    }

    // Compute the normalized distance to the border
    float normalizedDistance = distanceToCenter / sphereRadius;

    return normalizedDistance;
}

float stepify(float value, int steps)
{
    value = steps * value;
    value = round(value);
    value /= steps;
    return value;
}
#endif // __MATH_HLSLI__