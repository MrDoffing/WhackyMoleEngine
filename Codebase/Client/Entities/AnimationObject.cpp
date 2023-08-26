#include "pch.h"
#include "AnimationObject.h"

void AnimationObject::_draw(const float4x4& matrix)
{
	m_animation.draw(matrix);
}

void AnimationObject::_update(double dt)
{
	m_animation.update(dt);
}

void AnimationObject::read_sceneNode_internal(std::ifstream& file)
{
	std::string animName = fileRead(file);
	int animId = fileRead<int>(file);
	float speed = fileRead<float>(file);
	bool looping = fileRead<bool>(file);
	m_animation.load(animName);
	m_animation.setAnimation(animId);
	m_animation.setAnimationSpeed(speed);
	m_animation.setLooping(looping);
}

void AnimationObject::write_sceneNode_internal(std::ofstream& file)
{
	fileWrite(file, m_animation.getAnimationName());
	fileWrite(file, m_animation.getCurrentAnimationId());
	fileWrite(file, m_animation.getAnimationSpeed());
	fileWrite(file, m_animation.isLooping());
}

DirectX::BoundingBox AnimationObject::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

DrawableAnimation& AnimationObject::getAnimation()
{
	return m_animation;
}

const DrawableAnimation& AnimationObject::getAnimation() const
{
	return m_animation;
}

void AnimationObject::imgui_edit()
{
	if (ImGui::BeginTabBar("TabBar")) {
		if (ImGui::BeginTabItem("Transform")) {
			ObjectNode::imgui_properties();
			ImGui::EndTabItem();
		}
		if (ImGui::BeginTabItem("Animation")) {
			std::string loadedStr = "Loaded: " + m_animation.getAnimationName();
			ImGui::Text(loadedStr.c_str());
			if (ImGui::InputText("FBX Animation", &editInfo.animName, ImGuiInputTextFlags_EnterReturnsTrue)) {
				m_animation.load(editInfo.animName);
			}
			m_animation.imgui_properties();
			ImGui::EndTabItem();
		}
		ImGui::EndTabBar();
	}
}

AnimationObject::AnimationObject() : GameObject(Identifier::GetClassID<AnimationObject>(), PhysicsType::Static)
{
}
