#pragma once

class Keyframe
{
private:
	float time;
	std::map<int, float4x4> transforms; //Do i need to make a joint transform class or is matrix enough?

public:
	Keyframe(float time, std::map<int, float4x4> transforms);
};