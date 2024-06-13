#pragma once

// 3D Vector; 32 bit signed integer components
// taken from DirextXMath.h (XMINT3) to add equals operator
// Needed for a std::find operation
struct int3
{
	int32_t x;
	int32_t y;
	int32_t z;

	int3() = default;

	int3(const int3&) = default;
	int3& operator=(const int3&) = default;

	int3 operator-(const int& o) { return int3(x - o, y - o, z - o); };
	int3 operator+(const int& o) { return int3(x + o, y + o, z + o); };
	int3 operator*(const int& o) { return int3(x * o, y * o, z * o); };
	int3 operator/(const int& o) { return int3(x / o, y / o, z / o); };

	int3 operator-(const int3& o) { return int3(x - o.x, y - o.y, z - o.z); };
	int3 operator+(const int3& o) { return int3(x + o.x, y + o.y, z + o.z); };
	int3 operator*(const int3& o) { return int3(x * o.x, y * o.y, z * o.z); };
	int3 operator/(const int3& o) { return int3(x / o.x, y / o.y, z / o.z); };

	float3 operator-(const float3& o) { return float3(x - o.x, y - o.y, z - o.z); };
	float3 operator+(const float3& o) { return float3(x + o.x, y + o.y, z + o.z); };
	float3 operator*(const float3& o) { return float3(x * o.x, y * o.y, z * o.z); };
	float3 operator/(const float3& o) { return float3(x / o.x, y / o.y, z / o.z); };

	bool operator==(const int3& o) const { return x == o.x && y == o.y && z == o.z; } ;

	int3(int3&&) = default;
	int3& operator=(int3&&) = default;

	/*XM_CONSTEXPR*/ int3(int32_t _x, int32_t _y, int32_t _z) : x(_x), y(_y), z(_z) {}
	/*XM_CONSTEXPR*/ int3(float _x, float _y, float _z) : x((int32_t)_x), y((int32_t)_y), z((int32_t)_z) {}
	/*XM_CONSTEXPR*/ int3(float3 pos) : x((int32_t)pos.x), y((int32_t)pos.y), z((int32_t)pos.z) {}
	/*XM_CONSTEXPR*/ int3(int32_t _xyz) : x(_xyz), y(_xyz), z(_xyz) {}
	explicit int3(_In_reads_(3) const int32_t* pArray) : x(pArray[0]), y(pArray[1]), z(pArray[2]) {}

	int maximum() const { return max(max(x, y), z); };
	int minimum() const { return min(min(x, y), z); };
};


template<typename T>
using vec3D = std::vector<std::vector<std::vector<T>>>;

template<typename T>
using vec2D = std::vector<std::vector<T>>;

// allocates space for a 3D vector
template<typename T>
vec3D<T> makeVec3D(int x, int y, int z, T init)
{
	return vec3D<T>(x, vec2D<T>(y, std::vector<T>(z, init)));
}
template<typename T>
vec3D<T> makeVec3D(int3 sizes, T init)
{
	return makeVec3D<T>(sizes.x, sizes.y, sizes.z, init);
}
template<typename T>
vec3D<T> makeVec3D(int size, T init)
{
	return makeVec3D<T>(size, size, size, init);
}

template<typename T>
int3 getVec3DSizes(const vec3D<T>& vec)
{
	return int3((int)vec.size(), (int)vec[0].size(), (int)vec[0][0].size());
}