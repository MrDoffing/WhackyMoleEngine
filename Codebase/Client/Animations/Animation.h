#pragma once

struct Keyframe
{
	float timestamp = 0;
	std::map<int, float4x4> transforms;
};

class Animation
{
private:
	float m_animationLenght = 0;
	std::vector<Keyframe> m_keyframes;
public:

	Animation();
	~Animation();

	void addKeyframes(std::vector<Keyframe> keyframes);
	float getLenght();
};