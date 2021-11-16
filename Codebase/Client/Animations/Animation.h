#pragma once

struct Keyframe
{
	float timestamp = 0;
	std::map<int, float4x4> transforms;

	Keyframe()
	{

	}
	Keyframe(float timestamp, int id, float4x4 matrix)
	{
		this->timestamp = timestamp;
		this->transforms.insert(std::pair<int, float4x4>(id, matrix));
	}
};

class Animation
{
private:
	float m_animationLength = 0;
	std::vector<Keyframe> m_keyframes;
public:

	Animation();
	~Animation();

	void addKeyframe(float timestamp, int id, float4x4 matrix);
	void addTransform(int id, float4x4 matrix);
	void addKeyframes(std::vector<Keyframe> keyframes);
	void setLength(float lenght);
	float getLength();
};