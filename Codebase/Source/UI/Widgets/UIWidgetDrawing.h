#pragma once
#include "UIComponent.h"
#include "UIGroup.h"
#include "JsonCpp/include/json/json.h"

#define WIDGET_DRAWING_PATH "assets/UI/WidgetDrawings/"

class UIWidgetDrawing : public UIComponent
{
private:
	time_t m_ageOfLoadedFile = 0;
	std::string m_loadedFile;
	float m_hotReloadTimer = 0;
	const float m_hotReloadCycle = 2.f;

	std::shared_ptr<UIGroup> m_group;

	static bool s_colorLoopUpTableInitialized;
	static const std::string s_colorLookUpTableFilename;
	static std::map<std::string, Color> s_colorLookUpTable;

private:
	void draw(const D2D1::Matrix3x2F& transform) override;

	static std::shared_ptr<UIComponent> readWidget(std::string id, const Json::Value& node);
	static void readComponents(const std::shared_ptr<UIComponent>& parent, const Json::Value& node);

	void read(std::ifstream& file);
	bool read(std::string fullpath);
	//void write(std::ofstream& file) const; // not supported
	//void write(std::string fullpath); // not supported

	static void initColorLookUpTable();

	struct WidgetGeneralInfo {
		float2 position = float2(0.f, 0.f);
		float rotation = 0.f;
		float2 scale = float2(1.f, 1.f);
		UIRect rect;
	};
	static WidgetGeneralInfo parseWidgetGeneralInfo(const Json::Value& node);
	struct WidgetOutlineInfo {
		Color color;
		float thickness = 0;
	};
	static WidgetOutlineInfo parseWidgetOutlineInfo(const Json::Value& node);
	static Color parseColor(const Json::Value& node, const Color& defaultColor = Color(float3::One, 1.f));
	static HorAlign parseHorizontalAlignment(const Json::Value& node, HorAlign defaultAlignment);
	static VerAlign parseVerticalAlignment(const Json::Value& node, VerAlign defaultAlignment);
	static void parseAlignment(const Json::Value& node, VerAlign& verAlign, HorAlign& horAlign);

	std::string getFullLoadPath(std::string filepath) const;
	static time_t getAgeOfFile(std::string path);

public:

	void update(float dt);
	void load(std::string filepath);

	UIWidgetDrawing(UIPosition position = UIPosition());
};