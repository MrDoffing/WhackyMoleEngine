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
	keyframe.transforms[id] = matrix;
	m_keyframes.push_back(keyframe);
}

void Animation::addTransform(int id, float4x4 matrix)
{
}

void Animation::addKeyframes(std::vector<Keyframe> keyframes)
{
	m_keyframes.insert(m_keyframes.end(),keyframes.begin(), keyframes.end());
}

void Animation::setLength(float lenght)
{
	m_animationLength = lenght;
}

float Animation::getLength()
{
	return m_animationLength;
}

std::vector<Keyframe> Animation::getKeyframes()
{
	return m_keyframes;
}
