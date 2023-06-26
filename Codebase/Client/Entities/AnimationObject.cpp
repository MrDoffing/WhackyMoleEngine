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
	m_animation.load(animName);
	m_animation.setAnimation(animId, 1.f);
}

void AnimationObject::write_sceneNode_internal(std::ofstream& file)
{
	fileWrite(file, m_animation.getAnimationName());
	fileWrite(file, m_animation.getCurrentAnimationId());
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
