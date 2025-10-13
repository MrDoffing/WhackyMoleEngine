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

float4x4 Animation::blendMatrix(const float4x4& a, const float4x4& b, float weight)
{
	float4x4 resultMat;
	DirectX::SimpleMath::Matrix::Lerp(a, b, weight, resultMat);
	return resultMat;
}

void Animation::blendAnimation(const Keyframe& currentFrame, const Keyframe& blendFrame, float weight, int nrOfBones, Keyframe& result)
{
	Keyframe resultingKeyframe;
	float4x4 resultMat;
	for (int i = 0; i < nrOfBones; i++)
	{
		resultMat = blendMatrix(currentFrame.transforms[i], blendFrame.transforms[i], weight);
		result.transforms[i] = resultMat;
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

bool Animation::getInterpolatedKeyframe(float time, Keyframe& keyframe, int nrOfBones)
{
	int keyframeIdx = getKeyframeIndex(time);
	if (keyframeIdx == -1)
		return false;
	if (keyframeIdx == m_keyframes.size() - 1) {
		keyframe = m_keyframes[keyframeIdx];
		return true;
	}
	float weight = (time - m_keyframes[keyframeIdx].timestamp) / (m_keyframes[keyframeIdx + 1].timestamp - m_keyframes[keyframeIdx].timestamp);
	blendAnimation(m_keyframes[keyframeIdx], m_keyframes[keyframeIdx + 1], weight, nrOfBones, keyframe);
	return true;
}

int Animation::getKeyframeIndex(float time)
{
	if (m_keyframes.size() == 0)
		return -1;
	if (time < m_keyframes.front().timestamp)
		return -1;
	if (time >= m_keyframes.back().timestamp)
		return (int)m_keyframes.size() - 1;

	int idxStart = 0;
	int idxEnd = (int)m_keyframes.size() - 1;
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
