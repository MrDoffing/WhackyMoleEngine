#include "pch.h"
#include "MeshObject.h"

void MeshObject::_draw(const float4x4& matrix)
{
	m_mesh.draw(matrix);
}

void MeshObject::read_sceneNode_internal(std::ifstream& file)
{
	std::string meshName = fileRead(file);
	m_mesh.load(meshName);
}

void MeshObject::write_sceneNode_internal(std::ofstream& file)
{
	fileWrite(file, m_mesh.getMeshName());
}

DirectX::BoundingBox MeshObject::getLocalBoundingBox() const
{
	return m_mesh.getLocalBoundingBox();
}

bool MeshObject::raycast_localSpace(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal)
{
	return m_mesh.raycast(rayPosition, rayDirection, distance, intersectionPosition, intersectionNormal);
}

void MeshObject::imgui_edit()
{
	if (ImGui::BeginTabBar("TabBar")) {
		if (ImGui::BeginTabItem("Transform")) {
			ObjectNode::imgui_properties();
			ImGui::EndTabItem();
		}
		if (ImGui::BeginTabItem("Mesh")) {
			std::string loadedStr = "Loaded: " + m_mesh.getMeshName();
			ImGui::Text(loadedStr.c_str());
			if (ImGui::InputText("FBX Mesh", &editInfo.meshName, ImGuiInputTextFlags_EnterReturnsTrue)) {
				m_mesh.load(editInfo.meshName);
			}
			ImGui::EndTabItem();
		}
		ImGui::EndTabBar();
	}
}

DrawableMesh& MeshObject::getDrawableMesh()
{
	return m_mesh;
}

const DrawableMesh& MeshObject::getDrawableMesh() const
{
	return m_mesh;
}

MeshObject::MeshObject() : GameObject(Identifier::GetClassID<MeshObject>(), PhysicsType::Static)
{
	ObjectNode::setNodeName("Mesh");
}
