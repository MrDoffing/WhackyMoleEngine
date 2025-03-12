#pragma once
#include <random>

/* Normalizes vector and returns it */
static float3 Normalize(float3 v) {
	v.Normalize();
	return v;
}

/* Modulus operation that also affects negative values */
static float Mod(float v, float mod)
{
	v = fmod(v, mod);
	if (v < 0)
		v = mod + v;
	return v;
}
static int Mod(int v, int mod)
{
	v = v % mod;
	if (v < 0)
		v = mod + v;
	return v;
}

/* Generate a random int between low to high */
static int RandomInt(int low, int high)
{
	int randomInt = low + Mod(rand(), (high - low + 1));
	return randomInt;
}

/* Generate a random float between low to high */
static float RandomFloat(float low = 0.f, float high = 1.f)
{
	float randomCoefficent = (float)(rand() % RAND_MAX) / (float)RAND_MAX; // normalize
	return low + randomCoefficent * (high - low);
}

/* Generate a random float3 between low to high */
static float3 RandomFloat3(float low = 0.f, float high = 1.f)
{
	return float3(RandomFloat(low, high), RandomFloat(low, high), RandomFloat(low, high));
}

/* Map value from interval [low, high] to new value corresponding to interval [newLow, newHigh] */
static float Map(float value, float low, float high, float newLow, float newHigh)
{
	float oldCoefficient = (value - low) / (high - low);
	return newLow + oldCoefficient * (newHigh - newLow);
}

/* Binds value to not go beyond min and max values */
template <typename TYPE> static TYPE Clamp(TYPE v, TYPE v_min, TYPE v_max)
{
	return (v > v_max ? v_max : (v < v_min ? v_min : v));
}

/* Clamp value between 0 and 1 */
static float Saturate(float f) {
	return Clamp<float>(f, 0.f, 1.f);
}

/* Lerp between two values. Parameters require addition and multiplication operators! */
template <typename VARTYPE> static VARTYPE Lerp(VARTYPE t1, VARTYPE t2, float mix)
{
	return (VARTYPE)(t1 * (1 - mix) + t2 * mix);
}

static float RadianToDegree(float rad)
{
	static const float RadToDeg = (180.f / DirectX::XM_PI);
	return rad * RadToDeg;
}
static float DegreeToRadian(float deg)
{
	static const float RadToDeg = (DirectX::XM_PI / 180.f);
	return deg * RadToDeg;
}

static float3 CreateVectorFromCone(float3 coneDirection, float coneAngle, float forwardRotationAngle) {
	float3 perpendicularVector = float3::Transform(float3(1, 0, 0), float4x4::CreateLookAt(float3(0.f), coneDirection, float3::Up));

	float3 coneVector = float3::TransformNormal(
		float3::TransformNormal(
			coneDirection,
			float4x4::CreateFromAxisAngle(perpendicularVector, coneAngle)),
		float4x4::CreateFromAxisAngle(coneDirection, forwardRotationAngle));
	return Normalize(coneVector);
}

// Taken from: https://en.wikipedia.org/wiki/Conversion_between_quaternions_and_Euler_angles
// Returns x: pitch, y: yaw, z: roll
static float3 ToEulerAngles(DirectX::SimpleMath::Quaternion q)
{
	float3 angles;

	double qw = q.w, qx = q.x, qy = q.y, qz = q.z;

	// roll (x-axis rotation)
	double sinr_cosp = 2. * (qw * qx + qy * qz);
	double cosr_cosp = 1. - 2. * (qx * qx + qy * qy);
	angles.x = (float)std::atan2(sinr_cosp, cosr_cosp);

	// pitch (y-axis rotation)
	double sinp = 2. * (qw * qy - qz * qx);
	if (std::abs(sinp) >= 1)
		angles.y = (float)std::copysign(M_PI / 2, sinp); // use 90 degrees if out of range
	else
		angles.y = (float)std::asin(sinp);

	// yaw (z-axis rotation)
	double siny_cosp = 2. * (qw * qz + qx * qy);
	double cosy_cosp = 1. - 2. * (qy * qy + qz * qz);
	angles.z = (float)std::atan2(siny_cosp, cosy_cosp);

	return angles;
}

// Taken from: https://en.wikipedia.org/wiki/Conversion_between_quaternions_and_Euler_angles
static DirectX::SimpleMath::Quaternion ToQuaternion(double yaw, double pitch, double roll) // yaw (Z), pitch (Y), roll (X)
{
	// Abbreviations for the various angular functions
	double cy = cos(roll * 0.5);
	double sy = sin(roll * 0.5);
	double cp = cos(yaw * 0.5);
	double sp = sin(yaw * 0.5);
	double cr = cos(pitch * 0.5);
	double sr = sin(pitch * 0.5);

	DirectX::SimpleMath::Quaternion q;
	q.w = (float)(cr * cp * cy + sr * sp * sy);
	q.x = (float)(sr * cp * cy - cr * sp * sy);
	q.y = (float)(cr * sp * cy + sr * cp * sy);
	q.z = (float)(cr * cp * sy - sr * sp * cy);

	return q;
}

// Returns x: pitch, y: yaw, z: roll
static float3 VectorToEulerAngles(float3 v)
{
	float3 dir = v;
	dir.Normalize();

	float2 mapY(dir.z, dir.x);
	float2 mapX(float2(dir.x, dir.z).Length(), dir.y);
	mapY.Normalize();
	mapX.Normalize();
	float rotY = (mapY.y >= 0) ? (acos(mapY.x)) : (-acos(mapY.x));
	float rotX = -((mapX.y >= 0) ? (acos(mapX.x)) : (-acos(mapX.x)));
	return float3(rotX, rotY, 0);
}

static DirectX::BoundingBox calcBoundingBoxFromPoints(const std::vector<float3>& points)
{
	float3 pmin, pmax;
	for (size_t i = 0; i < points.size(); i++)
	{
		float3 p = points[i];
		if (i == 0)
		{
			pmin = p;
			pmax = p;
		}
		else
		{
			pmin.x = min(pmin.x, p.x);
			pmin.y = min(pmin.y, p.y);
			pmin.z = min(pmin.z, p.z);

			pmax.x = max(pmax.x, p.x);
			pmax.y = max(pmax.y, p.y);
			pmax.z = max(pmax.z, p.z);
		}
	}
	DirectX::BoundingBox bb;
	DirectX::BoundingBox::CreateFromPoints(bb, pmin, pmax);
	return bb;
}

static bool SphereRayIntersection(float3 rayPosition, float3 rayDirection, float& distance, DirectX::BoundingSphere sphere, float3& intersectionPosition, float3& intersectionNormal)
{
	float sphereIntersectDist;
	if (sphere.Intersects(rayPosition, rayDirection, sphereIntersectDist) && sphereIntersectDist < distance)
	{
		distance = sphereIntersectDist;
		intersectionPosition = rayPosition + rayDirection * distance;
		intersectionNormal = intersectionPosition - sphere.Center;
		intersectionNormal.Normalize();
		return true;
	}
	return false;
}

static bool SphereCylinderIntersection(const float3& cylinderStart, const float3& cylinderEnd, float cylinderRadius, const float3& spherePos, float sphereRadius)
{
	bool hit = false;

	float3 cylinderDir = cylinderEnd - cylinderStart;
	float3 relativeSpherePos = spherePos - cylinderStart;

	float cylinderLen = cylinderDir.Length();
	float projectionLen = (relativeSpherePos.Dot(cylinderDir) / cylinderLen);

	if ( // Check if sphere is within cylinder interval
		 (0.0f <= (projectionLen + sphereRadius)) && ((projectionLen + sphereRadius) <= cylinderLen) ||
		 (0.0f <= (projectionLen - sphereRadius)) && ((projectionLen - sphereRadius) <= cylinderLen) ||
		 // Check if cylinder is within sphere, in case of a very large sphere or very small cylinder
		 ((projectionLen - sphereRadius) <= 0.0f)		 && (       0.0f <= projectionLen + sphereRadius) ||
		 ((projectionLen - sphereRadius) <= cylinderLen) && (cylinderLen <= projectionLen + sphereRadius)
		)
	{
		cylinderDir.Normalize();
		float3 rayProjection = projectionLen * cylinderDir;

		float3 result;
		relativeSpherePos.Cross(rayProjection, result);

		// Check if sphere is within cylinder radius
		if (result.Length() / rayProjection.Length() <= (cylinderRadius + sphereRadius))
		{
			hit = true;
		}
	}

	return hit;
}

/*
* Function smoothly interpolates value towards desired value overtime. Is framerate independent but requires delta time to operate.
* Returns interpolated value for frame. Call once per frame.
* interpolationCoefficient -> How fast it interpolates. Higher value is a faster interpolation. Dont go below zero.
*/
template<typename TYPE>
TYPE SmoothInterpolate(const TYPE& currentValue, const TYPE& desiredValue, float interpolationCoefficient, double dt) {
	return currentValue + (desiredValue - currentValue) * (1.f - (float)pow(pow(10.f, -interpolationCoefficient), dt));
}