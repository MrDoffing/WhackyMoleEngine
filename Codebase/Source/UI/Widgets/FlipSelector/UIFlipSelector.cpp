#include "pch.h"
#include "UIFlipSelector.h"
#include "UIPalette.h"
#include "UITextFormats.h"

void UIFlipSelector::onRectChange(const D2D1_RECT_F& rect)
{
}

void UIFlipSelector::setSelections(const std::vector<std::wstring>& selections)
{
	m_textSelections = selections;
	m_selectionText_cur->setText(getSelectedText());
	// Setup selector dots UI
	m_selectorDotsGroup->clearChildren();
	m_selectorDots.clear();
	{ // selector dots
		const float dotSize = 12.f;
		UIRect dotRect(float2::Zero, float2(dotSize), HorAlign::Center, VerAlign::Center);
		size_t dotCount = selections.size();
		const float offsetX = 13.f;
		const float totalWidth = dotSize * dotCount + offsetX * (dotCount - 1);
		for (size_t i = 0; i < dotCount; i++) // dots
		{
			std::shared_ptr<UIEllipse> node = std::make_shared<UIEllipse>(GridPosition(dotRect));
			node->setTranslation(-totalWidth / 2 + i * (dotSize + offsetX) + dotSize / 2, -1.f);
			if (i == 0)
				node->setSolidFillColor(UIPalette::V2::Orange);
			else
				node->setSolidFillColor(UIPalette::V2::Purple);
			node->setSolidOutline(UIPalette::V2::FlipSelectorBackgroundEdge, 2.f);
			m_selectorDotsGroup->addChild(node);
			m_selectorDots.push_back(node);
		}
	}
	setSelectedIdx(0);
}

std::wstring UIFlipSelector::getSelectedText() const
{
	if (m_selectedIdx < m_textSelections.size())
		return m_textSelections[m_selectedIdx];
	else
		return std::wstring();
}

size_t UIFlipSelector::getSelectedIdx() const
{
	return m_selectedIdx;
}

void UIFlipSelector::setSelectedIdx(size_t idx)
{
	if (idx < m_textSelections.size()) {
		m_selectionText_pre->setText(getSelectedText());
		m_selectorDots[m_selectedIdx]->setSolidFillColor(UIPalette::V2::Purple); // reset pre
		m_selectedIdx = idx;
		m_selectionText_cur->setText(getSelectedText());
		m_selectorDots[m_selectedIdx]->setSolidFillColor(UIPalette::V2::Orange); // set curr
	}
}

bool UIFlipSelector::updateInteraction(double dt)
{
	bool updated = false;
	m_btnLeft->updateInteraction(dt);
	if (m_btnLeft->checkMouseIntersection() && IO::mousePressed(IO::LEFT)) {
		setSelectedIdx(m_selectedIdx == 0 ? m_textSelections.size() - 1 : m_selectedIdx - 1);
		updated = true;
		m_animDir = false; // right anim
		m_animTime = 0.f; // reset anim
	}
	m_btnRight->updateInteraction(dt);
	if (m_btnRight->checkMouseIntersection() && IO::mousePressed(IO::LEFT)) {
		setSelectedIdx(m_selectedIdx == m_textSelections.size() - 1 ? 0 : m_selectedIdx + 1);
		updated = true;
		m_animDir = true; // left anim
		m_animTime = 0.f; // reset anim
	}

	auto bounceFunc = [](float x) {
		const float b = 1.85f;
		float a = x * b - b;
		return -a * a * a - a * a;
		};
	if (m_animTime < m_animTimeDuration) {
		m_animTime = Clamp<float>(m_animTime + (float)dt, 0, m_animTimeDuration);
		m_selectionText_pre->setVisibility(true);
		m_selectionText_cur->setVisibility(true);
		float animPre = Saturate(Map(m_animTime, 0, m_animTimeDuration / 2, 0, 1));
		float animCur = Saturate(Map(m_animTime, m_animTimeDuration / 2, m_animTimeDuration, 0, 1));
		if (m_animDir) {
			m_selectionText_pre->setTranslation(-bounceFunc(1 - animPre) * 50.f, 0.f);
			m_selectionText_cur->setTranslation(bounceFunc(animCur) * 50.f, 0.f);
			m_selectionText_pre->setOpacity(Saturate(Map(animPre, 0.8f, 1.f, 1, 0)));
			m_selectionText_cur->setOpacity(Saturate(Map(animCur, 0, 0.2f, 0, 1)));
		}
		else {
			// Flip animation
			m_selectionText_pre->setTranslation(bounceFunc(1 - animPre) * 50.f, 0.f);
			m_selectionText_cur->setTranslation(-bounceFunc(animCur) * 50.f, 0.f);
			m_selectionText_pre->setOpacity(Saturate(Map(animPre, 0.8f, 1.f, 1, 0)));
			m_selectionText_cur->setOpacity(Saturate(Map(animCur, 0, 0.2f, 0, 1)));
		}
	}
	else {
		m_selectionText_pre->setVisibility(false);
		m_selectionText_pre->setOpacity(1.f);
		m_selectionText_pre->setTranslation(0.f, 0.f);
		m_selectionText_cur->setVisibility(true);
		m_selectionText_cur->setOpacity(1.f);
		m_selectionText_cur->setTranslation(0.f, 0.f);
	}

	return updated;
}

UIFlipSelector::UIFlipSelector(GridPosition position)
{
	setGridPosition(position);

	m_group = std::make_shared<UIGroup>();
	UIComponent::addChild(m_group);

	UIRect rect = UIComponent::getLocalRect();

	{ // background 1
		std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(GridPosition(rect));
		node->setSolidFillColor(UIPalette::V2::FlipSelectorBackgroundEdge);
		node->setRoundness(15.f);
		m_group->addChild(node);
	}
	{ // background 2
		const float horPadding = 5.f;
		const float verPadding = 1.f;
		std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(GridPosition(D2D1::RectF(rect.left + horPadding, rect.top + verPadding, rect.right - horPadding, rect.bottom - verPadding)));
		node->setSolidFillColor(UIPalette::V2::FlipSelectorBackground);
		node->setRoundness(12.f);
		m_group->addChild(node);
	}
	{ // Selection Text Pre
		std::shared_ptr<Text> node = std::make_shared<Text>(
			GridPosition(rect),
			UITextFormats::CreateFormat(L"Gogono Cocoa Mochi", (rect.bottom - rect.top) * 0.4f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
			L"<UNSET>");
		m_group->addChild(node);
		m_selectionText_pre = node;
	}
	{ // Selection Text Cur
		std::shared_ptr<Text> node = std::make_shared<Text>(
			GridPosition(rect),
			UITextFormats::CreateFormat(L"Gogono Cocoa Mochi", (rect.bottom - rect.top) * 0.4f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
			L"<UNSET>");
		m_group->addChild(node);
		m_selectionText_cur = node;
	}
	const float buttonShadow = 5.f;
	const float2 buttonSize = float2(rect.bottom - rect.top - 10.f, rect.bottom - rect.top - 10.f - buttonShadow);
	{ // Button Left
		std::shared_ptr<UIButton> node = std::make_shared<UIButton>(GridPosition(float2(rect.left + 8.f, (rect.top + rect.bottom) / 2 - buttonShadow / 2), buttonSize, HorAlign::Left, VerAlign::Center));
		node->setText(UITextFormats::CreateFormat(L"Gogono Cocoa Mochi", (rect.bottom - rect.top) * 0.6f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), L"<");
		node->setShadowOffset(buttonShadow);
		node->setColor(UIPalette::V2::Orange, UIPalette::V2::DarkOrange, UIPalette::White);
		node->setEdgeRoundess(8.f);
		node->init();
		m_group->addChild(node);
		m_btnLeft = node;
	}
	{ // Button Right
		std::shared_ptr<UIButton> node = std::make_shared<UIButton>(GridPosition(float2(rect.right - 8.f, (rect.top + rect.bottom) / 2 - buttonShadow / 2), buttonSize, HorAlign::Right, VerAlign::Center));
		node->setText(UITextFormats::CreateFormat(L"Gogono Cocoa Mochi", (rect.bottom - rect.top) * 0.6f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), L">");
		node->setShadowOffset(buttonShadow);
		node->setColor(UIPalette::V2::Orange, UIPalette::V2::DarkOrange, UIPalette::White);
		node->setEdgeRoundess(8.f);
		node->init();
		m_group->addChild(node);
		m_btnRight = node;
	}
	{ // selection dots group
		std::shared_ptr<UIGroup> dotsGroup = std::make_shared<UIGroup>();
		dotsGroup->setTranslation(rect.edge(HorAlign::Center, VerAlign::Bottom));
		m_group->addChild(dotsGroup);
		m_selectorDotsGroup = dotsGroup;
	}
}
