#include "pch.h"
#include "LightSourceObject.h"

void LightSourceObject::_draw(const float4x4& matrix)
{
	switch (m_type)
	{
	case LightSourceType::Pointlight: {
		float3 globalPosition = float3::Transform(float3(0, 0, 0), matrix);
		m_pointlight.setPosition(globalPosition);
		m_pointlight.draw();
		if (m_showDebugLines)
			m_pointlight.drawDebugLines(float3(0, 0, 1));
		break;
	}
	case LightSourceType::Spotlight: {
		float3 globalPosition = float3::Transform(float3(0, 0, 0), matrix);
		float3 globalDirection = float3::TransformNormal(float3(0, 0, 1), matrix);
		m_spotlight.setPosition(globalPosition);
		m_spotlight.setDirection(globalDirection);
		m_spotlight.draw();
		if (m_showDebugLines)
			m_spotlight.drawDebugLines(float3(0, 0, 1));
		break;
	}
	}
}

void LightSourceObject::read_sceneNode_internal(std::ifstream& file)
{
	fileRead(file, m_type);
	fileRead(file, m_showDebugLines);
	// Pointlight
	m_pointlight.setPosition(fileRead<float3>(file));
	m_pointlight.setRadius(fileRead<float>(file));
	m_pointlight.setDiffuseColor(fileRead<float3>(file));
	m_pointlight.setSpecularColor(fileRead<float3>(file));
	// Spotlight
	m_spotlight.setPosition(fileRead<float3>(file));
	m_spotlight.setRadius(fileRead<float>(file));
	m_spotlight.setAngle(fileRead<float>(file));
	m_spotlight.setDirection(fileRead<float3>(file));
	m_spotlight.setFalloffPower(fileRead<float>(file));
	m_spotlight.setDiffuseColor(fileRead<float3>(file));
	m_spotlight.setSpecularColor(fileRead<float3>(file));
}

void LightSourceObject::write_sceneNode_internal(std::ofstream& file)
{
	fileWrite(file, m_type);
	fileWrite(file, m_showDebugLines);
	// Pointlight
	fileWrite(file, m_pointlight.getPosition());
	fileWrite(file, m_pointlight.getRadius());
	fileWrite(file, m_pointlight.getDiffuseColor());
	fileWrite(file, m_pointlight.getSpecularColor());
	// Spotlight
	fileWrite(file, m_spotlight.getPosition());
	fileWrite(file, m_spotlight.getRadius());
	fileWrite(file, m_spotlight.getAngle());
	fileWrite(file, m_spotlight.getDirection());
	fileWrite(file, m_spotlight.getFalloffPower());
	fileWrite(file, m_spotlight.getDiffuseColor());
	fileWrite(file, m_spotlight.getSpecularColor());
}

DirectX::BoundingBox LightSourceObject::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

LightSourceType LightSourceObject::getLightSourceType() const
{
	return m_type;
}

void LightSourceObject::imgui_edit()
{
	if (ImGui::BeginTabBar("TabBar")) {
		if (ImGui::BeginTabItem("Transform")) {
			if (m_type == LightSourceType::Pointlight)
				ObjectNode::imgui_properties(false, true, true);
			if (m_type == LightSourceType::Spotlight)
				ObjectNode::imgui_properties(false, false, true);
			ImGui::EndTabItem();
		}
		if (ImGui::BeginTabItem("Light")) {
			SimpleImGui::ComboSelector("Type", m_type, LightSourceTypeStrings);
			ImGui::Checkbox("Debug Lines", &m_showDebugLines);
			if (m_type == LightSourceType::Pointlight) {
				float radius = m_pointlight.getRadius();
				if (ImGui::SliderFloat("Radius", &radius, 0, 20))
					m_pointlight.setRadius(radius);
				float3 diffuse = m_pointlight.getDiffuseColor();
				if (ImGui::ColorEdit3("Diffuse", (float*)(&diffuse)))
					m_pointlight.setDiffuseColor(diffuse);
				float3 specular = m_pointlight.getSpecularColor();
				if (ImGui::ColorEdit3("Specular", (float*)(&specular)))
					m_pointlight.setSpecularColor(specular);
			}
			else if (m_type == LightSourceType::Spotlight) {
				float radius = m_spotlight.getRadius();
				if (ImGui::SliderFloat("Radius", &radius, 0, 20))
					m_spotlight.setRadius(radius);
				float3 diffuse = m_spotlight.getDiffuseColor();
				if (ImGui::ColorEdit3("Diffuse", (float*)(&diffuse)))
					m_spotlight.setDiffuseColor(diffuse);
				float3 specular = m_spotlight.getSpecularColor();
				if (ImGui::ColorEdit3("Specular", (float*)(&specular)))
					m_spotlight.setSpecularColor(specular);
				//float angle = RadianToDegree(m_spotlight.getAngle());
				//if (ImGui::SliderAngle("Angle", &angle, 0, 179))
				//	m_spotlight.setAngle(DegreeToRadian(angle));'
				float angle = (m_spotlight.getAngle());
				if (ImGui::SliderAngle("Angle", &angle, 0, 179))
					m_spotlight.setAngle((angle));
				float falloff = m_spotlight.getFalloffPower();
				if (ImGui::SliderFloat("Falloff", &falloff, 0, 20))
					m_spotlight.setFalloffPower(falloff);
				bool volumetricLight = m_spotlight.getVolymetricLight();
				if (ImGui::Checkbox("Volumetric Light", &volumetricLight))
					m_spotlight.setVolymetricLight(volumetricLight);
				if (ImGui::InputText("Light Cookie", &m_lightCookie, ImGuiInputTextFlags_EnterReturnsTrue))
					m_spotlight.setLightCookie(m_lightCookie);
			}

			ImGui::EndTabItem();
		}
		ImGui::EndTabBar();
	}
}

LightSourceObject::LightSourceObject() : GameObject(Identifier::GetClassID<LightSourceObject>(), PhysicsType::Static)
{
	ObjectNode::setNodeName("Light");
}
