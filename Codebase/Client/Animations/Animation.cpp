#include "pch.h"
#include "Animation.h"

int Animation::binaryKeyframeSearch(const std::vector<Keyframe>& keyframes, float time, int idxStart, int idxEnd)
{
	int idxDiff = idxEnd - idxStart;
	if (idxDiff == 0)
		return idxStart;
	else if (idxDiff == 1) {
		if (time >= keyframes[idxEnd].timestamp)
			return idxEnd;
		else
			return idxStart;
	}
	else {
		int midIdx = idxStart + idxDiff / 2;
		bool isGreaterThanMid = (time >= keyframes[midIdx].timestamp);
		if (isGreaterThanMid) {
			return binaryKeyframeSearch(keyframes, time, midIdx, idxEnd);
		}
		else {
			return binaryKeyframeSearch(keyframes, time, idxStart, midIdx);
		}
	}
}

Animation::Animation()
{
}

Animation::Animation(int id, std::string name, const std::vector<Keyframe>& keyframes, float animationLength) :
	m_animationId(id),
	m_name(name),
	m_keyframes(keyframes),
	m_animationLength(animationLength)
{

}

Animation::~Animation()
{
}

float Animation::getLength() const
{
	return m_animationLength;
}

std::vector<Keyframe>& Animation::getKeyframes()
{
	return m_keyframes;
}

const std::vector<Keyframe>& Animation::getKeyframes() const
{
	return m_keyframes;
}

Keyframe& Animation::getKeyframe(int index)
{
	return m_keyframes[index];
}

const Keyframe* Animation::getKeyframe(float time)
{
	int keyframeIdx = getKeyframeIndex(time);
	if (keyframeIdx == -1)
		return nullptr;
	return &m_keyframes[keyframeIdx];
}

int Animation::getKeyframeIndex(float time)
{
	if (m_keyframes.size() == 0)
		return -1;
	if (time < m_keyframes.front().timestamp)
		return -1;
	if (time >= m_keyframes.back().timestamp)
		return m_keyframes.size() - 1;

	int idxStart = 0;
	int idxEnd = m_keyframes.size() - 1;
	return binaryKeyframeSearch(m_keyframes, time, idxStart, idxEnd);
}

std::string Animation::getName() const
{
	return m_name;
}

int Animation::getId() const
{
	return m_animationId;
}
