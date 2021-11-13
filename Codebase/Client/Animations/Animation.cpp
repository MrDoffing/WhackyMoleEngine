#include "pch.h"
#include "Animation.h"

Animation::Animation()
{
}

Animation::~Animation()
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
