#include "pch.h"
#include "Animation3D.h"

float Animation3D::getTotalTime() const
{
	if (m_keyFrames.size() < 2)
		return 0;
	float totalTime = 0;
	for (size_t i = 0; i < m_keyFrames.size() - 1; i++)
		totalTime += m_keyFrames[i].m_time;
	return totalTime;
}

float Animation3D::getCurrentTime() const
{
	if (m_keyFrames.size() < 2)
		return 0;
	float currentTime = 0;
	for (size_t i = 0; i < m_keyFrames.size() - 1; i++)
	{
		if (i < m_frameIndex)
			currentTime += m_keyFrames[i].m_time;
		else if (i == m_frameIndex)
			currentTime += m_animationTimer;
	}
	return currentTime;
}

void Animation3D::setCurrentTime(float time)
{
	if (m_keyFrames.size() < 2)
		return;
	float currentTime = 0;
	for (size_t i = 0; i < m_keyFrames.size() - 1; i++)
	{
		currentTime += m_keyFrames[i].m_time;
		if (time < currentTime)
		{
			m_frameIndex = i;
			m_animationTimer = time - (currentTime - m_keyFrames[i].m_time);
			break;
		}
	}
}

void Animation3D::play()
{
	m_animating = true;
}

void Animation3D::pause()
{
	m_animating = false;
}

void Animation3D::stop()
{
	m_animating = false;
	m_animationTimer = 0;
	m_frameIndex = 0;
}

bool Animation3D::isPlaying() const
{
	return m_animating;
}

bool Animation3D::isLooping() const
{
	return m_loop;
}

void Animation3D::setLoop(bool state)
{
	m_loop = state;
}

void Animation3D::update(double dt)
{
	if (isPlaying() && m_keyFrames.size() >= 2)
	{
		m_animationTimer += (float)dt;
		if (m_animationTimer >= m_keyFrames[m_frameIndex].m_time)
		{
			if (m_frameIndex + 1 < m_keyFrames.size() - 1)
			{
				// next frame
				m_animationTimer = m_animationTimer - m_keyFrames[m_frameIndex].m_time;
				m_frameIndex++;
			}
			else
			{
				// end of animation
				if (isLooping())
				{
					// restart
					stop();
					play();
				}
				else
				{
					// pause
					pause();
				}
			}
		}
		m_animationTimer = Clamp<float>(m_animationTimer, 0, m_keyFrames[m_frameIndex].m_time);
	}
}

void Animation3D::load(std::string animationName)
{
}

float4x4 Animation3D::getAnimationMatrix() const
{
	if (m_keyFrames.size() == 0)
		return float4x4::Identity;
	else if (m_keyFrames.size() == 1)
		return m_keyFrames[0].m_transform.getMatrix();
	else if (m_frameIndex == m_keyFrames.size() - 1)
		return m_keyFrames[m_frameIndex].m_transform.getMatrix();
	else
	{
		float4x4 m1 = m_keyFrames[m_frameIndex + 0].m_transform.getMatrix();
		float4x4 m2 = m_keyFrames[m_frameIndex + 1].m_transform.getMatrix();
		float factor = m_animationTimer / m_keyFrames[m_frameIndex].m_time;
		return Lerp<float4x4>(m1, m2, factor);
	}
}

void Animation3D::imgui_animationData()
{
	if (ImGui::Button("Play"))
		play();
	ImGui::SameLine();
	if (ImGui::Button("Pause"))
		pause();
	ImGui::SameLine();
	if (ImGui::Button("Stop"))
		stop();
	ImGui::Text("Frame: %i", m_frameIndex);
	ImGui::Text("Time: %.2f", m_animationTimer);
	float anim = getCurrentTime();
	ImGui::SetNextItemWidth(100);
	if (ImGui::SliderFloat("Animation", &anim, 0, getTotalTime(), "%.2f"))
		setCurrentTime(anim);
	ImGui::Checkbox("Looping", &m_loop);
	ImGui::Separator();
	if (ImGui::Button("Add Frame"))
		m_keyFrames.push_back(KeyFrame());
	for (size_t i = 0; i < m_keyFrames.size(); i++)
	{
		bool open = true;
		std::string hStr = "KeyFrame[" + std::to_string(i) + "]";
		if (ImGui::CollapsingHeader(hStr.c_str(), &open))
		{
			ImGui::PushID(i);
			ImGui::InputFloat("Time", &m_keyFrames[i].m_time);
			ImGui::InputFloat3("Translation", (float*)&m_keyFrames[i].m_transform.m_translation);
			ImGui::InputFloat4("Rotation", (float*)&m_keyFrames[i].m_transform.m_rotation);
			ImGui::InputFloat3("Scale", (float*)&m_keyFrames[i].m_transform.m_scale);
			ImGui::PopID();
		}
		if (!open)
		{
			// delete frame
			m_keyFrames.erase(m_keyFrames.begin() + i);
			i--;
		}
	}
}
