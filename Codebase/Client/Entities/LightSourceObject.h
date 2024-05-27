#pragma once
#include "GameObject.h"
#include "Pointlight.h"
#include "Spotlight.h"

enum class LightSourceType : uint8_t {
	Pointlight,
	Spotlight,
	LENGTH
};

class LightSourceObject : public GameObject {
private:
	PointLight m_pointlight;
	Spotlight m_spotlight;
	std::string m_lightCookie; // spotlight only
	bool m_showDebugLines = false;

	std::array<std::string, (size_t)LightSourceType::LENGTH> LightSourceTypeStrings = {
		"Pointlight", "Spotlight"
	};

	LightSourceType m_type = LightSourceType::Pointlight;

private:
	void _draw(const float4x4& matrix) override;

	void read_sceneNode_internal(std::ifstream& file) override;
	void write_sceneNode_internal(std::ofstream& file) override;

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;
	LightSourceType getLightSourceType() const;

	void imgui_edit() override;

	LightSourceObject();
};