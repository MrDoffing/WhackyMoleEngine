#pragma once
#include "UIComponent.h"
#include "UIGroup.h"
#include "UIRectangle.h"
#include "UIEllipse.h"
#include "Text.h"
#include "UIButton.h"

class UIFlipSelector : public UIComponent
{
private:
	std::vector<std::wstring> m_textSelections;
	size_t m_selectedIdx = 0;

	std::shared_ptr<UIGroup> m_group;
	std::shared_ptr<UIButton> m_btnLeft;
	std::shared_ptr<UIButton> m_btnRight;
	std::shared_ptr<Text> m_selectionText_pre;
	std::shared_ptr<Text> m_selectionText_cur;
	std::shared_ptr<UIGroup> m_selectorDotsGroup;
	std::vector<std::shared_ptr<UIEllipse>> m_selectorDots;

	// Switch Anim
	const float m_animTimeDuration = 0.5f;
	float m_animTime = m_animTimeDuration;
	bool m_animDir = true; // true -> left, false -> right

private:

	void onRectChange(const D2D1_RECT_F& rect) override;

public:
	void setSelections(const std::vector<std::wstring>& selections);

	std::wstring getSelectedText() const;
	size_t getSelectedIdx() const;
	void setSelectedIdx(size_t idx);

	// Returns true if changed selection
	bool updateInteraction(double dt);

	UIFlipSelector(GridPosition position);
};

