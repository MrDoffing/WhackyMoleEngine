#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"
#include "Controls.h"
#include "GroupMatchmakingWidget.h"
#include "CommonMenuFoundation.h"

class ControlEntry : public UIComponent
{
private:
	std::shared_ptr<UIGroup> m_UIRoot;

	Controls::ControlFunction m_function;
	std::shared_ptr<UIButton> m_inputButton;
	std::shared_ptr<keyIcon> m_buttonIcon;
	void draw(const D2D1::Matrix3x2F& transform) override;
public:
	ControlEntry(float2 pos, UIPosition position, Controls::ControlFunction function, ConsoleType type) noexcept;
	virtual ~ControlEntry() = default;
	bool newKeyBind(float dt);
	Controls::ControlFunction getFunction();
	void updateInput(float dt);
};


class RemapUIState : public StateItem, public CommonMenuFoundation, public EventListener
{
private:
	std::shared_ptr<UIGroup> m_UIRoot;

	std::shared_ptr<Text> m_title;
	std::shared_ptr<Text> m_keyboardTitle;
	std::shared_ptr<Text> m_mouseTitle;
	std::shared_ptr<Text> m_xboxTitle;
	//std::shared_ptr<Text> m_playstationTitle;
	//std::shared_ptr<Text> m_switchTitle;
	std::shared_ptr<Text> m_inputPrompt;

	std::vector<std::shared_ptr<Text>> m_functions;

	//it would be much better long term to have a single dynamic list, rather than multiple from a user perspective. But then we can't bind a function to both keyboard and mouse
	std::vector<std::shared_ptr<ControlEntry>> m_keyboardButtons;
	std::vector<std::shared_ptr<ControlEntry>> m_mouseButtons;
	std::vector<std::shared_ptr<ControlEntry>> m_xboxButtons;
	//std::vector<std::shared_ptr<ControlEntry>> m_playstationButtons;
	//std::vector<std::shared_ptr<ControlEntry>> m_switchButtons;

	std::shared_ptr<GroupMatchmakingWidget> m_groupMatchmakingWidget;
	std::shared_ptr<Button> m_resetButton;

	//std::vector<ControlEntry> m_remapButtons;

	bool m_remapKeyboard = false;
	bool m_remapMouse = false;
	bool m_remapGamePad = false;
	Controls::ControlFunction m_remapFunction;

	bool remapKeyboard();
	bool remapMouse();
	bool remapGamePad();
	void resetCurrentBindings();

	bool m_leaveState = false;
	void onEvent(const Event* e) override;

public:
	RemapUIState();

	void init() override;
	void destruct() override;
	void update(float dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};

