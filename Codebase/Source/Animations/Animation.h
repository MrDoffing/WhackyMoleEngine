#pragma once

struct Keyframe
{
	float timestamp = 0;
	float4x4 transforms[200]; //Hardcoded, need to fix 
};

class Animation
{
private:
	float m_animationLength = 0;
	std::vector<Keyframe> m_keyframes;
	std::string m_name = "";
	int m_animationId = 0;

private:
	/*
	* Binary Search
	* Checks if middle keyframe timestamp is lesser or greater than time.
	* Searches beginning to middle of vector if time is lesser.
	* Searches middle to end of vector if time is greater.
	* Finds the keyframe index in Log(n) number of steps. (Complexity: O(log(n)) )
	*/
	static int binaryKeyframeSearch(const std::vector<Keyframe>& keyframes, float time, int idxStart, int idxEnd);

	static float4x4 blendMatrix(const float4x4& a, const float4x4& b, float weight);
	void blendAnimation(const Keyframe& currentFrame, const Keyframe& blendFrame, float weight, int nrOfBones, Keyframe& result);

public:

	Animation();
	Animation(int id, std::string name, const std::vector<Keyframe>& keyframes, float animationLength);
	~Animation();

	int getId() const;
	std::string getName() const;
	float getLength() const;
	std::vector<Keyframe>& getKeyframes();
	const std::vector<Keyframe>& getKeyframes() const;

	Keyframe& getKeyframe(int index);
	const Keyframe* getKeyframe(float time);
	bool getInterpolatedKeyframe(float time, Keyframe& keyframe, int nrOfBones);
	int getKeyframeIndex(float time);

};