#include "pch.h"
#include "UIWidgetDrawing.h"

// Widgets
#include "UIRectangle.h"
#include "UIEllipse.h"
#include "UIShape.h"
#include "UIButton.h"
#include "Text.h"

bool UIWidgetDrawing::s_colorLoopUpTableInitialized = false;
const std::string UIWidgetDrawing::s_colorLookUpTableFilename = "color_list.json";
std::map<std::string, Color> UIWidgetDrawing::s_colorLookUpTable;

void UIWidgetDrawing::draw(const D2D1::Matrix3x2F& transform)
{
	if (m_group)
		m_group->render(transform);
}

std::shared_ptr<UIComponent> UIWidgetDrawing::readWidget(std::string id, const Json::Value& node)
{
	// Read Type
	const std::string widget = node.get("Widget", "").asString();

	// Read General Info
	const WidgetGeneralInfo widgetGeneralInfo = parseWidgetGeneralInfo(node);

	// Read widget specific nodes
	std::shared_ptr<UIComponent> component;
	// check if widget is common or custom component
	size_t widgetFindJsonOffset = widget.find(".json", 0);
	if (widgetFindJsonOffset != std::string::npos) {
		// custom component
		std::shared_ptr<UIWidgetDrawing> element = std::make_shared<UIWidgetDrawing>();
		component = element;
		element->load(widget);
	}
	else {
		// common component
		if (widget == "Group")
			component = std::make_shared<UIGroup>();
		else if (widget == "Rectangle") {
			std::shared_ptr<UIRectangle> element = std::make_shared<UIRectangle>();
			component = element;
			element->setSolidFillColor(parseColor(node["Fill_Color"]));
			WidgetOutlineInfo outline = parseWidgetOutlineInfo(node["Outline"]);
			element->setSolidOutline(outline.color, outline.thickness);
			element->setRoundness(node.get("Roundess", 0.f).asFloat());
		}
		else if (widget == "Ellipse")
			component = std::make_shared<UIEllipse>();
		else if (widget == "Shape")
			component = std::make_shared<UIShape>();
		else if (widget == "Button")
			component = std::make_shared<UIButton>();
		else if (widget == "Text")
			component = std::make_shared<Text>();
		else
			ErrorLogger::logError("Failed creating non-existing widget type: '" + widget + "'");
	}

	component->setTranslation(widgetGeneralInfo.position);
	component->setRotation(widgetGeneralInfo.rotation);
	component->setScale(widgetGeneralInfo.scale);
	component->setUIPosition(UIPosition(widgetGeneralInfo.rect));

	// Read Components
	readComponents(component, node["Components"]);

	return component;
}

void UIWidgetDrawing::readComponents(const std::shared_ptr<UIComponent>& parent, const Json::Value& node)
{
	if (!node.isNull()) {
		const Json::Value::Members& members = node.getMemberNames();
		for (const std::string& memberStr : members)
		{
			const Json::Value& nodeChild = node[memberStr];
			const std::string idChild = memberStr;
			std::shared_ptr<UIComponent> uiChild = readWidget(idChild, nodeChild);
			parent->addChild(uiChild);
		}
	}
}

void UIWidgetDrawing::read(std::ifstream& file)
{
	// Set locale to C to ensure locale-independent number parsing (avoids comma decimal separator issues)
	std::locale oldLocale = std::locale::global(std::locale("C"));
	Json::Value node_root;
	file >> node_root;
	std::locale::global(oldLocale); // Restore previous locale
	// Read Components
	m_group = std::make_shared<UIGroup>();
	readComponents(m_group, node_root);
}

bool UIWidgetDrawing::read(std::string fullpath)
{
	std::ifstream file(fullpath);
	bool success = file.is_open();
	if (success) {
		read(file);
		file.close();
	}
	else
		ErrorLogger::logError("Failed reading from path: " + fullpath);
	return success;
}

UIWidgetDrawing::WidgetGeneralInfo UIWidgetDrawing::parseWidgetGeneralInfo(const Json::Value& node)
{
	WidgetGeneralInfo generalInfo;
	// General Info
	// - Transform
	const Json::Value& nodeTransformPosition = node["Position"];
	if (!nodeTransformPosition.isNull()) {
		generalInfo.position.x = nodeTransformPosition.get("x", generalInfo.position.x).asFloat();
		generalInfo.position.y = nodeTransformPosition.get("y", generalInfo.position.y).asFloat();
	}
	generalInfo.rotation = node.get("Rotation", generalInfo.rotation).asFloat();
	const Json::Value& nodeTransformScale = node["Scale"];
	if (nodeTransformScale.isObject()) {
		generalInfo.scale.x = nodeTransformScale.get("x", generalInfo.scale.x).asFloat();
		generalInfo.scale.y = nodeTransformScale.get("y", generalInfo.scale.y).asFloat();
	}
	else if (nodeTransformScale.isNumeric()) {
		generalInfo.scale = float2(nodeTransformScale.asFloat());
	}
	// - Rect
	UIRect widgetRect;
	const Json::Value& nodeRect = node["Rect"];
	if (!nodeRect.isNull()) {
		const Json::Value& nodeRectPosition = nodeRect["Position"];
		if (nodeRectPosition.isNull()) {
			// left, right, top, bottom
			generalInfo.rect.left = nodeRect.get("Left", generalInfo.rect.left).asFloat();
			generalInfo.rect.right = nodeRect.get("Right", generalInfo.rect.right).asFloat();
			generalInfo.rect.top = nodeRect.get("Top", generalInfo.rect.top).asFloat();
			generalInfo.rect.bottom = nodeRect.get("Bottom", generalInfo.rect.bottom).asFloat();
		}
		else {
			// position, size, hor alignemnt, ver alignment
			float2 rectPosition;
			if (!nodeRectPosition.isNull()) {
				rectPosition.x = nodeRectPosition.get("x", rectPosition.x).asFloat();
				rectPosition.y = nodeRectPosition.get("y", rectPosition.y).asFloat();
			}
			const Json::Value& nodeRectSize = nodeRect["Size"];
			float2 rectSize;
			if (nodeRectSize.isObject()) {
				rectSize.x = nodeRectSize.get("x", rectSize.x).asFloat();
				rectSize.y = nodeRectSize.get("y", rectSize.y).asFloat();
			}
			else if (nodeRectSize.isNumeric())
				rectSize = float2(nodeRectSize.asFloat());
			HorAlign horAlign = parseHorizontalAlignment(nodeRect["Hor_Align"], HorAlign::Center);
			VerAlign verAlign = parseVerticalAlignment(nodeRect["Ver_Align"], VerAlign::Center);
			parseAlignment(nodeRect["Alignment"], verAlign, horAlign); // will not overwrite if 'alignment' not present
			generalInfo.rect = UIRect(rectPosition, rectSize, horAlign, verAlign);
		}
	}
	return generalInfo;
}

UIWidgetDrawing::WidgetOutlineInfo UIWidgetDrawing::parseWidgetOutlineInfo(const Json::Value& node)
{
	WidgetOutlineInfo outlineInfo;
	if (node.isObject()) {
		outlineInfo.color = parseColor(node["Color"]);
		outlineInfo.thickness = node.get("Thickness", 0.f).asFloat();
	}
	return outlineInfo;
}

Color UIWidgetDrawing::parseColor(const Json::Value& node, const Color& defaultColor)
{
	Color col = defaultColor;
	if (node.isString()) {
		std::string colStr = node.asString();
		if (!s_colorLoopUpTableInitialized)
			initColorLookUpTable();
		auto iter = s_colorLookUpTable.find(colStr);
		if (iter != s_colorLookUpTable.end())
			col = (*iter).second;
	}
	else if (node.isObject()) {
		// r, g, b, a (optional)
		float4 rgba;
		rgba.x = node.get("r", 0).asFloat() / 255;
		rgba.y = node.get("g", 0).asFloat() / 255;
		rgba.z = node.get("b", 0).asFloat() / 255;
		rgba.w = node.get("a", 255).asFloat() / 255;
		col = Color(rgba);
	}
	return col;
}

HorAlign UIWidgetDrawing::parseHorizontalAlignment(const Json::Value& node, HorAlign defaultAlignment)
{
	if (node.isString()) {
		std::string alignStr = node.asString();
		if (alignStr == "Left")
			return HorAlign::Left;
		else if (alignStr == "Center")
			return HorAlign::Center;
		else if (alignStr == "Right")
			return HorAlign::Right;
		else
			return defaultAlignment;
	}
	else
		return defaultAlignment;
}

VerAlign UIWidgetDrawing::parseVerticalAlignment(const Json::Value& node, VerAlign defaultAlignment)
{
	if (node.isString()) {
		std::string alignStr = node.asString();
		if (alignStr == "Top")
			return VerAlign::Top;
		else if (alignStr == "Center")
			return VerAlign::Center;
		else if (alignStr == "Bottom")
			return VerAlign::Bottom;
		else
			return defaultAlignment;
	}
	else
		return defaultAlignment;
}

void UIWidgetDrawing::parseAlignment(const Json::Value& node, VerAlign& verAlign, HorAlign& horAlign)
{
	if (node.isString()) {
		std::string alignStr = node.asString();
		if (alignStr.find("Top") != std::string::npos)
			verAlign = VerAlign::Top;
		else if (alignStr.find("Bottom") != std::string::npos)
			verAlign = VerAlign::Bottom;
		else
			verAlign = VerAlign::Center;
		if (alignStr.find("Left") != std::string::npos)
			horAlign = HorAlign::Left;
		else if (alignStr.find("Right") != std::string::npos)
			horAlign = HorAlign::Right;
		else
			horAlign = HorAlign::Center;
	}
}

std::string UIWidgetDrawing::getFullLoadPath(std::string filepath) const
{
	return std::string(WIDGET_DRAWING_PATH) + "Widgets/" + filepath;
}

time_t UIWidgetDrawing::getAgeOfFile(std::string path)
{
	struct stat desc;
	if (SimpleFilesystem::getFileDesc(path, desc))
		return desc.st_mtime;
	return time_t(0);
}

void UIWidgetDrawing::initColorLookUpTable()
{
	if (s_colorLoopUpTableInitialized)
		return;
	s_colorLoopUpTableInitialized = true;

	std::string path = std::string(WIDGET_DRAWING_PATH) + s_colorLookUpTableFilename;
	std::ifstream file(path);
	bool success = file.is_open();
	if (success) {
		// Set locale to C to ensure locale-independent number parsing (avoids comma decimal separator issues)
		std::locale oldLocale = std::locale::global(std::locale("C"));
		Json::Value node_root;
		file >> node_root;
		std::locale::global(oldLocale); // Restore previous locale
		// Read Colors
		const Json::Value::Members& members = node_root.getMemberNames();
		for (const std::string& member : members)
		{
			const Json::Value& node = node_root[member];
			Color col = Color(float4::One); // default white
			if (node.isString()) {
				// parse hex (0xRRGGBB or 0xRRGGBBAA
				const std::string hexStr = node.asString();
				const bool has0x = hexStr.find("0x") == 0;
				if ((has0x && hexStr.length() == 8) || hexStr.length() == 6) { // if -> 0xRRGGBB
					unsigned long hex = std::stoul(hexStr, nullptr, 16);
					col = Color(UINT32(hex), 1.f);
				}
				else if ((has0x && hexStr.length() == 10) || hexStr.length() == 8) { // if -> 0xRRGGBBAA
					unsigned long hex = std::stoul(hexStr, nullptr, 16);
					char opacity = hex & 0xFF;
					hex = hex >> 8;
					col = Color(UINT32(hex), float(opacity) / 255.f);
				}
			}
			else if (node.isObject()) {
				// parse rgba
				float4 rgba;
				rgba.x = node.get("r", 0.f).asFloat() / 255;
				rgba.y = node.get("g", 0.f).asFloat() / 255;
				rgba.z = node.get("b", 0.f).asFloat() / 255;
				rgba.w = node.get("a", 255.f).asFloat() / 255;
				col = Color(rgba);
			}
			s_colorLookUpTable[member] = col;
		}

		file.close();
	}
	else
		ErrorLogger::logError("Failed reading from path: " + path);
}

void UIWidgetDrawing::update(float dt)
{
	if (m_loadedFile != "") {
		m_hotReloadTimer += dt;
		if (m_hotReloadTimer > m_hotReloadCycle) {
			m_hotReloadTimer -= m_hotReloadCycle;
			const std::string fullpath = getFullLoadPath(m_loadedFile);
			const time_t currAge = getAgeOfFile(fullpath);
			if (currAge > m_ageOfLoadedFile) {
				load(m_loadedFile);
			}
		}
	}
}

void UIWidgetDrawing::load(std::string filepath)
{
	const std::string fullpath = getFullLoadPath(filepath);
	m_loadedFile = filepath;
	m_ageOfLoadedFile = getAgeOfFile(fullpath);
	read(fullpath);
}

UIWidgetDrawing::UIWidgetDrawing(UIPosition position) : UIComponent()
{
	setUIPosition(position);
}
