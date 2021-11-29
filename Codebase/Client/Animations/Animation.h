#pragma once

struct Keyframe
{
	float timestamp = 0;
	float4x4 transforms[41]; //Hardcoded after doc, need to fix 
};

class Animation
{
private:
	float m_animationLength = 0;
	std::vector<Keyframe> m_keyframes;
	std::string m_name ="";
	int m_animationId = 0;
public:

	Animation();
	~Animation();

	void addKeyframe(float timestamp, int id, float4x4& matrix);
	void addKeyframes(std::vector<Keyframe> &keyframes);
	void setLength(float lenght);
	float getLength();
	std::vector<Keyframe>& getKeyframes();
	Keyframe& getKeyframe(int index);
	void setName(std::string name);
	std::string getName();
	void setId(int id);
	int getId();

};