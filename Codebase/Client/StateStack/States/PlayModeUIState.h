#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"
#include "NetworkUtility.h"
#include "CommonMenuFoundation.h"
#include "GamePadHandler.h"

class SelectionCard;

class PlayModeUIState : public StateItem, public CommonMenuFoundation
{
private:
	// Menu Foundation
	std::shared_ptr<Text> m_title;
	std::shared_ptr<Button> m_backButton;

	// Menu
	std::shared_ptr<UIGroup> m_group;

	std::shared_ptr<SelectionCard> m_lobbyListCard;
	std::shared_ptr<SelectionCard> m_quickplayCard;
	std::shared_ptr<SelectionCard> m_sandboxCard;

public:
	PlayModeUIState();

	void init() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};