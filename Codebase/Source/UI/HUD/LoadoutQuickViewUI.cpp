#include "pch.h"
#include "LoadoutQuickViewUI.h"
#include "_UIWidgets.h"

void LoadoutQuickViewUI::refreshUI()
{
}

void LoadoutQuickViewUI::draw(const D2D1::Matrix3x2F& transform)
{
	// Render background, covering entire screen
	const float2 screenSize((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);
	D2D1::Matrix3x2F invMat = transform;
	invMat.Invert();
	m_background->setUIPosition(UIPosition(float2(0, 0), screenSize, HorAlign::Left, VerAlign::Top)); // force to cover entire screen
	m_background->render(invMat); // undo transformation to get back to display space.
}

void LoadoutQuickViewUI::setupUI_ability(std::stack<UIGroup*>& groupQueue, float2 position, std::wstring svgIcon, std::wstring abilityName, Controls::ControlFunction function, std::wstring description)
{
	UIGroup* group = groupQueue.top();
	std::shared_ptr<UIGroup> iconGroup = std::make_shared<UIGroup>();
	iconGroup->setTranslation(position);
	group->addChild(iconGroup);

	float2 iconSize;
	{
		std::shared_ptr<keyIcon> icon = std::make_shared<keyIcon>(float2(), keyIcon::ButtonSize::SMALL, function, ConsoleType::DYNAMIC);
		iconSize = icon->getIconSize();
	}

	groupQueue.push(iconGroup.get());
	group = groupQueue.top();
	{ // background
		float2 pos(-10, 0);
		float2 size(100, 100);
		std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(UIPosition(pos, size, HorAlign::Right, VerAlign::Top));
		group->addChild(shape);
		shape->setCenterFillGradient(Color(0x707070, 1.f), Color(0x424242, 1.f));
		shape->setSolidOutline(UIPalette::White, 5.f);
		shape->setRoundness(5.f);
	}
	{ // svg
		float padding = 3.f;
		float2 pos(-10 - padding, padding);
		float2 size(100 - padding * 2, 100 - padding * 2);
		std::shared_ptr<SVGLoader> shape = std::make_shared<SVGLoader>(UIPosition(pos, size, HorAlign::Right, VerAlign::Top), svgIcon);
		group->addChild(shape);
	}
	{ // Ability Name text
		float2 pos = float2(20 + iconSize.x, 0);
		float2 size(300, 30);
		std::shared_ptr<Text> shape = std::make_shared<Text>(UIPosition(pos, size, HorAlign::Left, VerAlign::Top), m_textFormat_medium, abilityName);
		group->addChild(shape);
		shape->setColor(Color(0x03a5fc, 1.f));
	}
	{ // Control Icon
		float2 pos = float2(10 + iconSize.x / 2.0f, 35);
		std::shared_ptr<keyIcon> shape = std::make_shared<keyIcon>(pos, keyIcon::ButtonSize::SMALL, function, ConsoleType::DYNAMIC);
		group->addChild(shape);
	}
	{ // Description text
		float2 pos(0, 35 + 25);
		float2 size(300, 30);
		std::shared_ptr<Text> shape = std::make_shared<Text>(UIPosition(pos, size, HorAlign::Left, VerAlign::Top), m_textFormat_small, description);
		group->addChild(shape);
	}
	groupQueue.pop();
	group = groupQueue.top();
}

void LoadoutQuickViewUI::setupUI_tool(std::stack<UIGroup*>& groupQueue, std::wstring toolHeader, const SupplyLoadoutQuickViewEvent& eventData)
{
	UIGroup* group = groupQueue.top();
	{ // tools
		{ // Header
			float2 pos(0, 0);
			float2 size(400, 50);
			std::shared_ptr<Text> shape = std::make_shared<Text>(UIPosition(pos, size, HorAlign::Center, VerAlign::Center), m_textFormat_largeCentered, toolHeader);
			group->addChild(shape);
		}
		{ // Tool Name
			float2 pos(0, 20 + 10 + 15);
			float2 size(400, 50);
			std::shared_ptr<Text> shape = std::make_shared<Text>(UIPosition(pos, size, HorAlign::Center, VerAlign::Center), m_textFormat_smallCentered, eventData.toolName);
			group->addChild(shape);
			shape->setColor(Color(0x7a7979, 1.f));
		}
		for (size_t i = 0; i < eventData.controlsInfo.size(); i++)
		{
			const auto& info = eventData.controlsInfo[i];
			float2 position = float2(0, 100.f + (100.f + 40.f) * i);
			setupUI_ability(groupQueue, position, info.svgIcon, info.actionName, (Controls::ControlFunction)info.controls_controlFunction, info.description);
		}
	}
}

void LoadoutQuickViewUI::setInfo(const SupplyLoadoutQuickViewEvent& eventData)
{
	UIGroup* group = nullptr;
	std::wstring toolHeader;
	switch (eventData.toolType)
	{
	case SupplyLoadoutQuickViewEvent::ToolControls::MeleeTool:
		group = m_group_meleeTool.get();
		toolHeader = L"Melee Tool";
		break;
	case SupplyLoadoutQuickViewEvent::ToolControls::ExplosiveTool:
		group = m_group_explosiveTool.get();
		toolHeader = L"Explosive Tool";
		break;
	case SupplyLoadoutQuickViewEvent::ToolControls::MovementTool:
		group = m_group_movementTool.get();
		toolHeader = L"Movement Tool";
		break;
	}
	if (group) {
		group->clearChildren();

		std::stack<UIGroup*> groupQueue;
		groupQueue.push(group);
		setupUI_tool(groupQueue, toolHeader, eventData);
	}
}

void LoadoutQuickViewUI::activate()
{
	m_animTimer = m_animDuration;
}

void LoadoutQuickViewUI::update(float dt)
{
	bool isAnimating = (m_animTimer >= 0.f);
	if (isAnimating) {
		m_animTimer = max(m_animTimer - dt, 0.f);
		float animFactor = 1.f - m_animTimer / m_animDuration;

		std::function<float(float)> smoothInterpolation = [=](float x) {
			return 1.f - powf(1.f - sin(x * 3.1415f * 0.5f), 2);
			};
		float backgroundOpacity = Saturate(Map(animFactor, 0.0f, 0.3f, 0, 1));
		m_backgroundHeader->getFillBrush().setOpacity(backgroundOpacity);
		m_background->getFillBrush().setOpacity(backgroundOpacity);
		m_group_meleeTool->setScale(1.f, smoothInterpolation(Saturate(Map(animFactor, 0.2f, 0.5f, 0, 1))));
		m_group_explosiveTool->setScale(1.f, smoothInterpolation(Saturate(Map(animFactor, 0.4f, 0.7f, 0, 1))));
		m_group_movementTool->setScale(1.f, smoothInterpolation(Saturate(Map(animFactor, 0.6f, 0.9f, 0, 1))));
	}
}

LoadoutQuickViewUI::LoadoutQuickViewUI(UIPosition position)
{
	setUIPosition(position);
	m_group = std::make_shared<UIGroup>();
	m_group->setUIPosition(UIPosition(float2(0, 0), float2(0, 0)));
	UINode::addChild(m_group);
	D2D1_RECT_F rect = m_UIPosition.getRect();
	float2 rectPos(rect.left, rect.top);
	float2 rectSize(rect.right - rect.left, rect.bottom - rect.top);

	m_textFormat_header = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 100.0f);
	m_textFormat_header->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);

	m_textFormat_large = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 40.0f);
	m_textFormat_large->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	m_textFormat_largeCentered = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 40.0f);
	m_textFormat_largeCentered->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);

	m_textFormat_medium = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 30.0f);
	m_textFormat_medium->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	m_textFormat_mediumCentered = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 30.0f);
	m_textFormat_mediumCentered->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);

	m_textFormat_small = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 20.0f);
	m_textFormat_small->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	m_textFormat_smallCentered = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 20.0f);
	m_textFormat_smallCentered->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);

	std::stack<UIGroup*> groupQueue;
	groupQueue.push(m_group.get());
	UIGroup* group = groupQueue.top();
	{ // background
		float2 pos = rectPos;
		float2 size = rectSize;
		std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(UIPosition(pos, size, HorAlign::Left, VerAlign::Top));
		//group->addChild(shape);
		shape->setSolidFillColor(Color(float3::Zero, 0.75f));
		m_background = shape;
	}
	{ // Header
		float2 pos(70, 70);
		float2 size(rectSize.x, 50);
		std::shared_ptr<Text> shape = std::make_shared<Text>(UIPosition(pos, size, HorAlign::Left, VerAlign::Top), m_textFormat_header, L"Loadout");
		group->addChild(shape);
		shape->setSkew(-7.f, 0.f);
		m_backgroundHeader = shape;
	}
	{ // tools Melee
		std::shared_ptr<UIGroup> toolGroup = std::make_shared<UIGroup>();
		toolGroup->setTranslation(float2(300, 300));
		group->addChild(toolGroup);
		m_group_meleeTool = toolGroup;
	}
	{ // tools explosive
		std::shared_ptr<UIGroup> toolGroup = std::make_shared<UIGroup>();
		toolGroup->setTranslation(float2(300 + (500) * 1, 300));
		group->addChild(toolGroup);
		m_group_explosiveTool = toolGroup;
	}
	{ // tools movement
		std::shared_ptr<UIGroup> toolGroup = std::make_shared<UIGroup>();
		toolGroup->setTranslation(float2(300 + (500) * 2, 300));
		group->addChild(toolGroup);
		m_group_movementTool = toolGroup;
	}
}
