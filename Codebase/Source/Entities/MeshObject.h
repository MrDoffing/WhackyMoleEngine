#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"

class MeshObject : public GameObject {
private:
	DrawableMesh m_mesh;

	struct ImGuiEditInfo {
		std::string meshName;
	} editInfo;

private:
	void _draw(const float4x4& matrix) override;

	void read_sceneNode_internal(std::ifstream& file) override;
	void write_sceneNode_internal(std::ofstream& file) override;

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	bool raycast_localSpace(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal) override;

	void imgui_edit() override;

	DrawableMesh& getDrawableMesh();
	const DrawableMesh& getDrawableMesh() const;

	MeshObject();
};