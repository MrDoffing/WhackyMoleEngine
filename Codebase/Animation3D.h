#pragma once

struct Transform {
	float3 m_translation;
	DirectX::SimpleMath::Quaternion m_rotation;
	float3 m_scale = float3::One;
	float4x4 getMatrix() const {
		return float4x4::CreateScale(m_scale) * float4x4::CreateFromQuaternion(m_rotation) * float4x4::CreateTranslation(m_translation);
	}
};

struct KeyFrame {
	Transform m_transform;
	float m_time = 1.f;
};

class Animation3D
{
private:


private:

	std::vector<KeyFrame> m_keyFrames;
	size_t m_frameIndex = 0;
	float m_animationTimer = 0;
	bool m_animating = false;
	bool m_loop = false;

private:


public:

	void play();
	void pause();
	void stop();
	bool isPlaying() const;

	bool isLooping() const;
	void setLoop(bool state);

	void update(double dt);

	void load(std::string animationName);

	float4x4 getAnimationMatrix() const;

	float getTotalTime() const;
	float getCurrentTime() const;
	void setCurrentTime(float time);

	void imgui_animationData();

};

