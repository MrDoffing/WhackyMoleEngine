#include "pch.h"
#include "UIWidgetDrawing.h"
#include "Localization.h"
#include "UIFonts.h"
#include "UITextFormats.h"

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

std::shared_ptr<UIComponent> UIWidgetDrawing::readWidget(std::string id, const Json::Value& node, const std::shared_ptr<UIComponent>& parent, const VariableEnvironment& parentVarEnv)
{

	// Read Type
	const std::string widget = node.get("Widget", "").asString();

	// Read General Info
	const WidgetGeneralInfo widgetGeneralInfo = parseWidgetGeneralInfo(node, parent, parentVarEnv);

	VariableEnvironment localVarEnv;
	localVarEnv.add(widgetGeneralInfo);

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
			element->setRoundness(node.get("Roundness", 0.f).asFloat());
		}
		else if (widget == "Ellipse") {
			std::shared_ptr<UIEllipse> element = std::make_shared<UIEllipse>();
			component = element;
			element->setSolidFillColor(parseColor(node["Fill_Color"]));
			WidgetOutlineInfo outline = parseWidgetOutlineInfo(node["Outline"]);
			element->setSolidOutline(outline.color, outline.thickness);
		}
		else if (widget == "Shape")
			component = std::make_shared<UIShape>();
		else if (widget == "Button") {
			std::shared_ptr<UIButton> element = std::make_shared<UIButton>();
			component = element;
		}
		else if (widget == "Text") {
			std::shared_ptr<Text> element = std::make_shared<Text>();
			component = element;
			// Text
			element->setText(node.get("Text", "").asString());
			// Localization
			const Json::Value& nodeLoc = node["Localization"];
			if (nodeLoc.isString()) {
				element->setText(Localization::getWString(str2wstr(nodeLoc.asString())));
			}
			// Format
			float fontSize = widgetGeneralInfo.rect.height();
			DWRITE_TEXT_ALIGNMENT fontTextAlignment = DWRITE_TEXT_ALIGNMENT::DWRITE_TEXT_ALIGNMENT_LEADING;
			DWRITE_PARAGRAPH_ALIGNMENT fontParagraphAlignment = DWRITE_PARAGRAPH_ALIGNMENT::DWRITE_PARAGRAPH_ALIGNMENT_NEAR;
			std::wstring fontName = UIFonts::GameUI::General();
			const Json::Value& nodeFormat = node["Format"];
			if (nodeFormat.isObject()) {
				fontSize = nodeFormat.get("Size", fontSize).asFloat();
				fontTextAlignment = parseTextAlignment(nodeFormat["Text_Alignment"], fontTextAlignment);
				fontParagraphAlignment = parseParagraphAlignment(nodeFormat["Paragraph_Alignment"], fontParagraphAlignment);
				std::string fontNameTemp = nodeFormat.get("Font_Name", "").asString();
				if (fontNameTemp != "")
					fontName = str2wstr(fontNameTemp);
			}
			element->setFormat(UITextFormats::CreateFormat(fontName, fontSize, fontTextAlignment, fontParagraphAlignment));
			// Color
			element->setColor(parseColor(node["Fill_Color"]));
		}
		else if (widget == "Divider") {
			std::shared_ptr<UIGroup> element = std::make_shared<UIGroup>();
			component = element;
			std::string splitStr = node.get("Split", "").asString();
			UIRect rectFirst = widgetGeneralInfo.rect;
			UIRect rectSecond = widgetGeneralInfo.rect;
			const Json::Value& nodeSplitOffset = node["Split_Offset"];
			if (splitStr == "Left") {
				float splitValue = (nodeSplitOffset.isNumeric() ? nodeSplitOffset.asFloat() : widgetGeneralInfo.rect.width() * 0.5f);
				rectFirst.right = rectFirst.left + splitValue;
				rectSecond.left = rectFirst.right;
			}
			else if (splitStr == "Right") {
				float splitValue = (nodeSplitOffset.isNumeric() ? nodeSplitOffset.asFloat() : widgetGeneralInfo.rect.width() * 0.5f);
				rectFirst.left = rectFirst.right - splitValue;
				rectSecond.right = rectFirst.left;
			}
			else if (splitStr == "Left_Relative") {
				float splitValue = (nodeSplitOffset.isNumeric() ? nodeSplitOffset.asFloat() : 0.5f) * widgetGeneralInfo.rect.width();
				rectFirst.right = rectFirst.left + splitValue;
				rectSecond.left = rectFirst.right;
			}
			else if (splitStr == "Right_Relative") {
				float splitValue = (nodeSplitOffset.isNumeric() ? nodeSplitOffset.asFloat() : 0.5f) * widgetGeneralInfo.rect.width();
				rectFirst.left = rectFirst.right - splitValue;
				rectSecond.right = rectFirst.left;
			}
			else if (splitStr == "Top") {
				float splitValue = (nodeSplitOffset.isNumeric() ? nodeSplitOffset.asFloat() : widgetGeneralInfo.rect.height() * 0.5f);
				rectFirst.bottom = rectFirst.top + splitValue;
				rectSecond.top = rectFirst.bottom;
			}
			else if (splitStr == "Bottom") {
				float splitValue = (nodeSplitOffset.isNumeric() ? nodeSplitOffset.asFloat() : widgetGeneralInfo.rect.height() * 0.5f);
				rectFirst.top = rectFirst.bottom - splitValue;
				rectSecond.bottom = rectFirst.top;
			}
			else if (splitStr == "Top_Relative") {
				float splitValue = (nodeSplitOffset.isNumeric() ? nodeSplitOffset.asFloat() : 0.5f) * widgetGeneralInfo.rect.height();
				rectFirst.bottom = rectFirst.top + splitValue;
				rectSecond.top = rectFirst.bottom;
			}
			else if (splitStr == "Bottom_Relative") {
				float splitValue = (nodeSplitOffset.isNumeric() ? nodeSplitOffset.asFloat() : 0.5f) * widgetGeneralInfo.rect.height();
				rectFirst.top = rectFirst.bottom - splitValue;
				rectSecond.bottom = rectFirst.top;
			}
			{ // Group First
				std::shared_ptr<UIGroup> group = std::make_shared<UIGroup>();
				group->setUIPosition(UIPosition(rectFirst));
				element->addChild(group);
				// Read Components
				WidgetGeneralInfo groupGeneralInfo;
				groupGeneralInfo.rect = group->getUIPosition().getRect();
				VariableEnvironment groupVarEnv;
				groupVarEnv.add(groupGeneralInfo);
				readComponents(group, groupVarEnv, node["Components_First"]);
			}
			{ // Group Second
				std::shared_ptr<UIGroup> group = std::make_shared<UIGroup>();
				group->setUIPosition(UIPosition(rectSecond));
				element->addChild(group);
				// Read Components
				WidgetGeneralInfo groupGeneralInfo;
				groupGeneralInfo.rect = group->getUIPosition().getRect();
				VariableEnvironment groupVarEnv;
				groupVarEnv.add(groupGeneralInfo);
				readComponents(group, groupVarEnv, node["Components_Second"]);
			}
		}
		else
			ErrorLogger::logError("Failed creating non-existing widget type: '" + widget + "'");
	}

	if (component) {
		// Debug Rect
		if (node.get("Debug_Rect", false).asBool()) {
			std::shared_ptr<UIRectangle> debugRect = std::make_shared<UIRectangle>(UIPosition(widgetGeneralInfo.rect));
			debugRect->setSolidFillColor(Color(float4(1.f, 0.f, 0.f, 0.5f)));
			component->addChild(debugRect);
		}

		component->setTranslation(widgetGeneralInfo.position);
		component->setRotation(widgetGeneralInfo.rotation);
		component->setScale(widgetGeneralInfo.scale);
		component->setUIPosition(UIPosition(widgetGeneralInfo.rect));

		// Read Components
		readComponents(component, localVarEnv, node["Components"]);
	}

	return component;
}

void UIWidgetDrawing::readComponents(const std::shared_ptr<UIComponent>& parent, const VariableEnvironment& parentVarEnv, const Json::Value& node)
{
	if (!node.isNull()) {
		const Json::Value::Members& members = node.getMemberNames();
		for (const std::string& memberStr : members)
		{
			const Json::Value& nodeChild = node[memberStr];
			const std::string idChild = memberStr;
			std::shared_ptr<UIComponent> uiChild = readWidget(idChild, nodeChild, parent, parentVarEnv);
			parent->addChild(uiChild);
		}
	}
}

void UIWidgetDrawing::read(std::ifstream& file)
{
	try {
		// Set locale to C to ensure locale-independent number parsing (avoids comma decimal separator issues)
		std::locale oldLocale = std::locale::global(std::locale("C"));
		Json::Value node_root;
		file >> node_root;
		std::locale::global(oldLocale); // Restore previous locale
		// Read Components
		m_group = std::make_shared<UIGroup>();
		readComponents(m_group, VariableEnvironment(), node_root);
	}
	catch (...) {
		ErrorLogger::logWarning("Failed to read .json file!");
	}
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

float UIWidgetDrawing::parseFloat(const Json::Value& node, const VariableEnvironment& parentVarEnv, float defaultValue)
{
	if (node.isNumeric())
		return node.asFloat();
	else if (node.isString())
		return parentVarEnv.get(node.asString(), defaultValue);
	else
		return defaultValue;
}

UIWidgetDrawing::WidgetGeneralInfo UIWidgetDrawing::parseWidgetGeneralInfo(const Json::Value& node, const std::shared_ptr<UIComponent>& parent, const VariableEnvironment& parentVarEnv)
{
	WidgetGeneralInfo generalInfo;
	generalInfo.rect = parent->getUIPosition().getRect(); // inherit parent by default
	// General Info
	// - Transform
	const Json::Value& nodeTransformPosition = node["Position"];
	if (!nodeTransformPosition.isNull()) {
		generalInfo.position.x = parseFloat(nodeTransformPosition["x"], parentVarEnv, generalInfo.position.x);
		generalInfo.position.y = parseFloat(nodeTransformPosition["y"], parentVarEnv, generalInfo.position.y);
	}
	generalInfo.rotation = parseFloat(node["Rotation"], parentVarEnv, generalInfo.rotation);
	const Json::Value& nodeTransformScale = node["Scale"];
	if (nodeTransformScale.isObject()) {
		generalInfo.scale.x = parseFloat(nodeTransformScale["x"], parentVarEnv, generalInfo.scale.x);
		generalInfo.scale.y = parseFloat(nodeTransformScale["y"], parentVarEnv, generalInfo.scale.y);
	}
	else if (nodeTransformScale.isNumeric()) {
		generalInfo.scale = float2(nodeTransformScale.asFloat());
	}
	// - Rect
	const Json::Value& nodeRect = node["Rect"];
	if (nodeRect.isObject()) {
		const Json::Value& nodeRectPosition = nodeRect["Position"];
		if (nodeRectPosition.isNull()) {
			// left, right, top, bottom
			generalInfo.rect.left = parseFloat(nodeRect["Left"], parentVarEnv, generalInfo.rect.left);
			generalInfo.rect.right = parseFloat(nodeRect["Right"], parentVarEnv, generalInfo.rect.right);
			generalInfo.rect.top = parseFloat(nodeRect["Top"], parentVarEnv, generalInfo.rect.top);
			generalInfo.rect.bottom = parseFloat(nodeRect["Bottom"], parentVarEnv, generalInfo.rect.bottom);
		}
		else {
			// position, size, hor alignemnt, ver alignment
			float2 rectPosition;
			if (!nodeRectPosition.isNull()) {
				rectPosition.x = parseFloat(nodeRectPosition["x"], parentVarEnv, rectPosition.x);
				rectPosition.y = parseFloat(nodeRectPosition["y"], parentVarEnv, rectPosition.y);
			}
			const Json::Value& nodeRectSize = nodeRect["Size"];
			float2 rectSize;
			if (nodeRectSize.isObject()) {
				rectSize.x = parseFloat(nodeRectSize["x"], parentVarEnv, rectSize.x);
				rectSize.y = parseFloat(nodeRectSize["y"], parentVarEnv, rectSize.y);
			}
			else if (nodeRectSize.isNumeric())
				rectSize = float2(nodeRectSize.asFloat());
			HorAlign horAlign = parseHorizontalAlignment(nodeRect["Hor_Align"], HorAlign::Center);
			VerAlign verAlign = parseVerticalAlignment(nodeRect["Ver_Align"], VerAlign::Center);
			parseAlignment(nodeRect["Alignment"], verAlign, horAlign); // will not overwrite if 'alignment' not present
			generalInfo.rect = UIRect(rectPosition, rectSize, horAlign, verAlign);
		}
	}
	else if (nodeRect.isString()) {
		std::string rectString = nodeRect.asString();
		if (rectString == "Inherit") {
			generalInfo.rect = parent->getUIPosition().getRect();
		}
	}
	// Rect Padding
	const Json::Value& nodeRectPadding = node["Rect_Padding"];
	if (nodeRectPadding.isNumeric()) {
		float rectPadding = nodeRectPadding.asFloat();
		generalInfo.rect = generalInfo.rect.inset(rectPadding);
	}
	else if (nodeRectPadding.isObject()) {
		float paddingLeft = parseFloat(nodeRectPadding["Left"], parentVarEnv, 0.f);
		float paddingRight = parseFloat(nodeRectPadding["Right"], parentVarEnv, 0.f);
		float paddingTop = parseFloat(nodeRectPadding["Top"], parentVarEnv, 0.f);
		float paddingBottom = parseFloat(nodeRectPadding["Bottom"], parentVarEnv, 0.f);
		generalInfo.rect = generalInfo.rect.inset(paddingLeft, paddingTop, paddingRight, paddingBottom);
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

DWRITE_TEXT_ALIGNMENT UIWidgetDrawing::parseTextAlignment(const Json::Value& node, DWRITE_TEXT_ALIGNMENT defaultValue)
{
	if (node.isString()) {
		std::string alignStr = node.asString();
		if (alignStr == "Leading")
			return DWRITE_TEXT_ALIGNMENT::DWRITE_TEXT_ALIGNMENT_LEADING;
		else if (alignStr == "Trailing")
			return DWRITE_TEXT_ALIGNMENT::DWRITE_TEXT_ALIGNMENT_TRAILING;
		else if (alignStr == "Center")
			return DWRITE_TEXT_ALIGNMENT::DWRITE_TEXT_ALIGNMENT_CENTER;
		else if (alignStr == "Justified")
			return DWRITE_TEXT_ALIGNMENT::DWRITE_TEXT_ALIGNMENT_JUSTIFIED;
	}
	return defaultValue;
}

DWRITE_PARAGRAPH_ALIGNMENT UIWidgetDrawing::parseParagraphAlignment(const Json::Value& node, DWRITE_PARAGRAPH_ALIGNMENT defaultValue)
{
	if (node.isString()) {
		std::string alignStr = node.asString();
		if (alignStr == "Near")
			return DWRITE_PARAGRAPH_ALIGNMENT::DWRITE_PARAGRAPH_ALIGNMENT_NEAR;
		else if (alignStr == "Far")
			return DWRITE_PARAGRAPH_ALIGNMENT::DWRITE_PARAGRAPH_ALIGNMENT_FAR;
		else if (alignStr == "Center")
			return DWRITE_PARAGRAPH_ALIGNMENT::DWRITE_PARAGRAPH_ALIGNMENT_CENTER;
	}
	return defaultValue;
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
