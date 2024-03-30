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
	m_pointlight.setIntensity(fileRead<float>(file));
	m_pointlight.setColor(fileRead<float3>(file));
	// Spotlight
	m_spotlight.setPosition(fileRead<float3>(file));
	m_spotlight.setRadius(fileRead<float>(file));
	m_spotlight.setIntensity(fileRead<float>(file));
	m_spotlight.setColor(fileRead<float3>(file));
	m_spotlight.setAngle(fileRead<float>(file));
	m_spotlight.setDirection(fileRead<float3>(file));
	m_spotlight.setFalloffPower(fileRead<float>(file));
}

void LightSourceObject::write_sceneNode_internal(std::ofstream& file)
{
	fileWrite(file, m_type);
	fileWrite(file, m_showDebugLines);
	// Pointlight
	fileWrite(file, m_pointlight.getPosition());
	fileWrite(file, m_pointlight.getRadius());
	fileWrite(file, m_pointlight.getIntensity());
	fileWrite(file, m_pointlight.getColor());
	// Spotlight
	fileWrite(file, m_spotlight.getPosition());
	fileWrite(file, m_spotlight.getRadius());
	fileWrite(file, m_spotlight.getIntensity());
	fileWrite(file, m_spotlight.getColor());
	fileWrite(file, m_spotlight.getAngle());
	fileWrite(file, m_spotlight.getDirection());
	fileWrite(file, m_spotlight.getFalloffPower());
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
				PointLight& light = m_pointlight;
				float radius = light.getRadius();
				if (ImGui::SliderFloat("Radius", &radius, 0, 20))
					light.setRadius(radius);
				float intensity = light.getIntensity();
				if (ImGui::SliderFloat("Intensity", &intensity, 0, 30))
					light.setIntensity(intensity);
				float3 color = light.getColor();
				if (ImGui::ColorEdit3("Color", (float*)(&color)))
					light.setColor(color);
			}
			else if (m_type == LightSourceType::Spotlight) {
				Spotlight& light = m_spotlight;
				float radius = light.getRadius();
				if (ImGui::SliderFloat("Radius", &radius, 0, 20))
					light.setRadius(radius);
				float intensity = light.getIntensity();
				if (ImGui::SliderFloat("Intensity", &intensity, 0, 50))
					light.setIntensity(intensity);
				float3 color = light.getColor();
				if (ImGui::ColorEdit3("Color", (float*)(&color)))
					light.setColor(color);
				//float angle = RadianToDegree(light.getAngle());
				//if (ImGui::SliderAngle("Angle", &angle, 0, 179))
				//	light.setAngle(DegreeToRadian(angle));'
				float angle = (light.getAngle());
				if (ImGui::SliderAngle("Angle", &angle, 0, 179))
					light.setAngle((angle));
				float falloff = light.getFalloffPower();
				if (ImGui::SliderFloat("Falloff", &falloff, 0, 20))
					light.setFalloffPower(falloff);
				bool volumetricLight = light.getVolymetricLight();
				if (ImGui::Checkbox("Volumetric Light", &volumetricLight))
					light.setVolymetricLight(volumetricLight);
				if (ImGui::InputText("Light Cookie", &m_lightCookie, ImGuiInputTextFlags_EnterReturnsTrue))
					light.setLightCookie(m_lightCookie);
				bool useShadowMapping = light.usingShadowMapping();
				if (ImGui::Checkbox("Shadow Mapping", &useShadowMapping)) {
					if (useShadowMapping)
						light.enableShadowMapping();
					else
						light.disableShadowMapping();
				}
			}

			ImGui::EndTabItem();
		}
		ImGui::EndTabBar();
	}
}

LightSourceObject::LightSourceObject() : GameObject(Identifier::GetClassID<LightSourceObject>(), PhysicsType::None)
{
	ObjectNode::setNodeName("Light");
}
