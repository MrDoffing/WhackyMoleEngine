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

	struct WidgetGeneralInfo {
		float2 position = float2(0.f, 0.f);
		float rotation = 0.f;
		float2 scale = float2(1.f, 1.f);
		UIRect rect;
	};
	struct VariableEnvironment {
		std::map<std::string, float> variables;
		void add(const std::string& variable, float value) {
			variables[variable] = value;
		}
		float get(const std::string& variable, float defaultValue) const {
			auto iter = variables.find(variable);
			return (iter != variables.end() ? iter->second : defaultValue);
		}
		void add(const WidgetGeneralInfo& info) {
			add("Inherit.Position.x", info.position.x);
			add("Inherit.Position.y", info.position.y);
			add("Inherit.Rotation", info.rotation);
			add("Inherit.Scale.x", info.scale.x);
			add("Inherit.Scale.y", info.scale.y);
			add("Inherit.Rect.Left", info.rect.left);
			add("Inherit.Rect.Right", info.rect.right);
			add("Inherit.Rect.Top", info.rect.top);
			add("Inherit.Rect.Bottom", info.rect.bottom);
			add("Inherit.Rect.Width", info.rect.width());
			add("Inherit.Rect.Height", info.rect.height());
			add("Inherit.Rect.Center.x", info.rect.center().x);
			add("Inherit.Rect.Center.y", info.rect.center().y);
		}
	};

private:
	void draw(const D2D1::Matrix3x2F& transform) override;

	static std::shared_ptr<UIComponent> readWidget(std::string id, const Json::Value& node, const std::shared_ptr<UIComponent>& parent, const VariableEnvironment& parentVarEnv);
	static void readComponents(const std::shared_ptr<UIComponent>& parent, const VariableEnvironment& parentVarEnv, const Json::Value& node);

	void read(std::ifstream& file);
	bool read(std::string fullpath);
	//void write(std::ofstream& file) const; // not supported
	//void write(std::string fullpath); // not supported

	static void initColorLookUpTable();

	static float parseFloat(const Json::Value& node, const VariableEnvironment& parentVarEnv, float defaultValue);
	static WidgetGeneralInfo parseWidgetGeneralInfo(const Json::Value& node, const std::shared_ptr<UIComponent>& parent, const VariableEnvironment& parentVarEnv);
	struct WidgetOutlineInfo {
		Color color;
		float thickness = 0;
	};
	static WidgetOutlineInfo parseWidgetOutlineInfo(const Json::Value& node);
	static Color parseColor(const Json::Value& node, const Color& defaultColor = Color(float3::One, 1.f));
	static HorAlign parseHorizontalAlignment(const Json::Value& node, HorAlign defaultAlignment);
	static VerAlign parseVerticalAlignment(const Json::Value& node, VerAlign defaultAlignment);
	static void parseAlignment(const Json::Value& node, VerAlign& verAlign, HorAlign& horAlign);
	static DWRITE_TEXT_ALIGNMENT parseTextAlignment(const Json::Value& node, DWRITE_TEXT_ALIGNMENT defaultValue);
	static DWRITE_PARAGRAPH_ALIGNMENT parseParagraphAlignment(const Json::Value& node, DWRITE_PARAGRAPH_ALIGNMENT defaultValue);

	std::string getFullLoadPath(std::string filepath) const;
	static time_t getAgeOfFile(std::string path);

public:

	void update(float dt);
	void load(std::string filepath);

	UIWidgetDrawing(UIPosition position = UIPosition());
};