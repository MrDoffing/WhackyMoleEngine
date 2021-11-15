#include "pch.h"
#include "Animation.h"

Animation::Animation()
{
}

Animation::~Animation()
{
}

void Animation::addKeyframe(float timestamp, int id, float4x4 matrix)
{
	Keyframe keyframe;
	keyframe.timestamp = timestamp;
	keyframe.transforms.insert(std::pair<int, float4x4>(id, matrix));
	m_keyframes.push_back(keyframe);
}

void Animation::addTransform(int id, float4x4 matrix)
{
}

void Animation::addKeyframes(std::vector<Keyframe> keyframes)
{
	this->m_keyframes = keyframes;
}

float Animation::getLenght()
{
	return m_animationLenght;
}
