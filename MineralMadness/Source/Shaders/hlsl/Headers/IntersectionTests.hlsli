#ifndef __INTERSECTION_TESTS_HLSLI__
#define __INTERSECTION_TESTS_HLSLI__

// Source: https://viclw17.github.io/2018/07/16/raytracing-ray-sphere-intersection
bool sphereIntersection(float3 rayPoint, float3 rayDir, float3 spherePoint, float sphereRadius, out float2 t)
{
	t = float2(0, 0);

	float3 sphereToRay = rayPoint - spherePoint;
	float a = dot(rayDir, rayDir);
	float b = 2 * dot(rayDir, sphereToRay);
	float c = dot(sphereToRay, sphereToRay) - sphereRadius * sphereRadius;

	float det = b * b - 4 * a * c;
	if (det < 0)
	{
		return false;
	}

	float t1 = (-b + sqrt(det)) / (2 * a);
	float t2 = (-b - sqrt(det)) / (2 * a);
	t.x = min(t1, t2);
	t.y = max(t1, t2);
	return true;
}

bool coneIntersection(float3 rayPos, float3 rayDir, float3 conePos, float4x4 viewMat, float coneAngle, out float2 t)
{
	rayPos -= conePos; // recenter
	rayPos = mul(float4(rayPos, 0.f), viewMat).xyz; // in cone system
	rayDir = mul(float4(rayDir, 0.f), viewMat).xyz; // in cone system

	t = float2(0, 0);
	float tanv = tan(coneAngle);
	float tan2v = tanv * tanv;
	float3 A = rayDir;
	float3 B = rayPos;
	float K = A.x * A.x + A.y * A.y - A.z * A.z * tan2v;
	float P = 2 * (A.x * B.x + A.y * B.y - A.z * B.z * tan2v) / K;
	float Q = (B.x * B.x + B.y * B.y - B.z * B.z * tan2v) / K;
	float pqDelta = (P * P / 4) - Q;
	bool intersection = pqDelta >= 0.f;
	if (intersection) {
		float sqrtDelta = sqrt(pqDelta);
		float t1 = -P / 2 - sqrtDelta;
		float t2 = -P / 2 + sqrtDelta;
		t.x = min(t1, t2);
		t.y = max(t1, t2);
	}
	return intersection;
}

#endif // __INTERSECTION_TESTS_HLSLI__