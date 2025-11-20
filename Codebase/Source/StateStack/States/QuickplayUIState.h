#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"
#include "NetworkUtility.h"
#include "CommonMenuFoundation.h"
#include "GroupMatchmakingWidget.h"

class GameModeOption : public UIComponent
{
private:
	std::shared_ptr<UIGroup> m_group;
	std::shared_ptr<UIRectangle> m_background;
	std::shared_ptr<UIRectangle> m_angelRing;

	// Localized text elements
	std::shared_ptr<Text> m_headerText;
	std::shared_ptr<Text> m_descriptionText;
	std::shared_ptr<Text> m_lockText;

	std::shared_ptr<UIGroup> m_lockGroup;
	bool m_isLocked = false;

	const float ANGEL_RING_DURATION = 1.f;
	const float ANGEL_RING_SIZE = 30.f;

	bool m_hover = false;
	float m_ringTimer = ANGEL_RING_DURATION;

	const float PADDING = 15.f;
	float2 m_sectionSize;

private:
	void draw(const D2D1::Matrix3x2F& transform) override
	{
		m_group->render(transform);
	}
public:

	void setLocked(bool locked)
	{
		m_isLocked = locked;
		m_lockGroup->setVisibility(locked);
	}
	void setTitle(std::wstring title)
	{
		if (m_headerText)
			m_headerText->setText(title);
	}
	void setDescription(std::wstring description)
	{
		if (m_descriptionText)
			m_descriptionText->setText(description);
	}
	void setLockText(std::wstring text)
	{
		if (m_lockText)
			m_lockText->setText(text);
	}
	void toggleLocked()
	{
		setLocked(!m_isLocked);
	}
	bool isLocked() const { return m_isLocked; }
	bool checkMouseClick() const
	{
		return m_hover && IO::mousePressed(IO::LEFT);
	}

	void updateInteraction(float dt)
	{
		m_ringTimer = Clamp(m_ringTimer + dt, 0.f, ANGEL_RING_DURATION);
		float animFactor = fmod(m_ringTimer, ANGEL_RING_DURATION) / ANGEL_RING_DURATION;
		m_angelRing->setUIPosition(UIPosition(float2(), m_sectionSize + float2(1, 1) * ANGEL_RING_SIZE * animFactor));
		m_angelRing->getOutlineBrush().setOpacity(1.f - animFactor);
		m_hover = m_background->checkMouseIntersection();
		if (m_ringTimer >= ANGEL_RING_DURATION && m_hover)
			m_ringTimer = 0;
		float currentScale = m_group->getScale().x;
		m_group->setScale(currentScale + ((m_hover ? 1.05f : 1.f) - currentScale) * (1.f - pow(0.00001f, dt)));
	}

	GameModeOption(std::wstring iconName, std::wstring title, std::wstring description)
	{
		std::shared_ptr<TextFormat> sectionHeaderTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 30.0f);
		sectionHeaderTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
		sectionHeaderTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
		std::shared_ptr<TextFormat> smallDescriptiveTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 20.f);
		smallDescriptiveTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
		smallDescriptiveTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

		float sectionWidth = 300.f;
		float imageWidth = sectionWidth - PADDING * 2;
		float imageHeight = imageWidth * 0.5f;
		m_sectionSize = float2(sectionWidth, PADDING + imageHeight + PADDING + 30 + PADDING + 45 + PADDING);
		std::shared_ptr<UIGroup> section = std::make_shared<UIGroup>();
		m_group = section;
		{ // background
			float2 pos(0, 0);
			float2 size = m_sectionSize;
			std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(UIPosition(pos, size));
			shape->getFillBrush().setSolidColor(UIPalette::Purple);
			shape->setSolidOutline(UIPalette::White, 2.5f);
			shape->setRoundness(10.f);
			section->addChild(shape);
			m_background = shape;
		}
		{ // angel ring
			float2 pos(0, 0);
			float2 size = m_sectionSize;
			std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(UIPosition(pos, size));
			shape->getFillBrush().setSolidColor(UIPalette::Transparent);
			shape->setSolidOutline(UIPalette::White, 2.5f);
			shape->setRoundness(10.f);
			section->addChild(shape);
			m_angelRing = shape;
		}
		{ // icon background
			float2 pos(0, -m_sectionSize.y / 2 + PADDING);
			float2 size(imageWidth, imageHeight);
			std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(UIPosition(pos, size, HorAlign::Center, VerAlign::Top));
			shape->getFillBrush().setSolidColor(UIPalette::DarkPurple);
			shape->setRoundness(7.5f);
			section->addChild(shape);
		}
		{ // icon
			float2 pos(0, -m_sectionSize.y / 2 + PADDING);
			float2 size(imageWidth, imageHeight);
			std::shared_ptr<SVGLoader> shape = std::make_shared<SVGLoader>(UIPosition(pos, size, HorAlign::Center, VerAlign::Top), iconName);
			section->addChild(shape);
		}
		{ // Header
			float2 size(m_sectionSize.x, 30);
			float2 pos(0, -m_sectionSize.y / 2 + imageHeight + PADDING * 2);
			std::shared_ptr<Text> shape = std::make_shared<Text>(UIPosition(pos, size, HorAlign::Center, VerAlign::Top), sectionHeaderTextFormat, title);
			section->addChild(shape);
			m_headerText = shape;
		}
		{ // description background
			float2 pos(0, m_sectionSize.y / 2 - PADDING);
			float2 size(m_sectionSize.x - PADDING * 2, 45);
			std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(UIPosition(pos, size, HorAlign::Center, VerAlign::Bottom));
			shape->getFillBrush().setSolidColor(UIPalette::DarkPurple);
			shape->setRoundness(7.5f);
			section->addChild(shape);
		}
		{ // description
			float2 pos(0, m_sectionSize.y / 2 - PADDING);
			float2 size(m_sectionSize.x - PADDING * 4, 45);
			std::shared_ptr<Text> shape = std::make_shared<Text>(UIPosition(pos, size, HorAlign::Center, VerAlign::Bottom), smallDescriptiveTextFormat, description);
			shape->setColor(D2D1::ColorF::Gray);
			section->addChild(shape);
			m_descriptionText = shape;
		}
		{ // locked
			m_lockGroup = std::make_shared<UIGroup>();
			section->addChild(m_lockGroup);
			{ // disable background
				float2 pos(0, 0);
				float2 size = m_sectionSize;
				std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(UIPosition(pos, size));
				shape->getFillBrush().setSolidColor(Color(0x000000, 0.75f));
				shape->setSolidOutline(UIPalette::White, 2.5f);
				shape->setRoundness(10.f);
				m_lockGroup->addChild(shape);
			}
			{ // disable Header
				float2 pos(0, 0);
				float2 size(m_sectionSize.x, 30);
				std::shared_ptr<Text> shape = std::make_shared<Text>(UIPosition(pos, size, HorAlign::Center, VerAlign::Center), sectionHeaderTextFormat, L"Disabled");
				m_lockGroup->addChild(shape);
				m_lockText = shape;
			}
		}
		setLocked(false);

		setUIPosition(UIPosition(float2(), m_sectionSize));

		UINode::addChild(m_group, false);
	}
};


class QuickplayUIState : public StateItem, public CommonMenuFoundation
{
private:
	// Menu Foundation
	std::shared_ptr<Text> m_title;
	std::shared_ptr<GroupMatchmakingWidget> m_groupMatchmakingWidget;

	std::shared_ptr<UIGroup> m_group;

	std::shared_ptr<UIGroup> m_modeOptiongroup;
	std::shared_ptr<GameModeOption> m_modeOption_4ffa;
	std::shared_ptr<GameModeOption> m_modeOption_8ffa;
	std::shared_ptr<GameModeOption> m_modeOption_2tms;
	std::shared_ptr<GameModeOption> m_modeOption_4tms;

	std::shared_ptr<Button> m_button_matchmake;
	std::shared_ptr<Checkbox> m_checkbox_autoRequeue;
	std::shared_ptr<Text> m_text_autoRequeue;
	std::shared_ptr<Text> m_text_autoRequeueLabel;

	std::shared_ptr<UIGroup> m_searchingSection;
	std::shared_ptr<UIGroup> m_searching_animGroup;
	std::shared_ptr<Text> m_searching_animText;
	std::shared_ptr<Text> m_searching_text;
	float m_searchAnimtimer = 0;

	bool m_inMatchmaking = false;

	bool m_autoRequeueToggle = false;
	bool m_autoRequeueEnabled = false;
	float m_autoRequeueTimer = 0.f;
	const float m_autoRequeueTimerDuration = 6.f;

private:
	float searchAnimation(float x)
	{
		return (1 - cos(x * DirectX::XM_PI)) * 0.5f;
	}

	static std::string toReadableTime(int seconds);

public:
	QuickplayUIState();

	void init() override;
	void destruct() override;
	void update(float dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;

private:
	void applyLocalizedTexts();

};