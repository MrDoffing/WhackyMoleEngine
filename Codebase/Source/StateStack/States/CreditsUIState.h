#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"
#include "GroupMatchmakingWidget.h"
#include "CommonMenuFoundation.h"

class CreditsUIState : public StateItem, public CommonMenuFoundation
{
private:
	std::shared_ptr<Text> m_title;

	// Category headers
	std::shared_ptr<Text> m_developersHeader;
	std::shared_ptr<Text> m_audioHeader;
	std::shared_ptr<Text> m_musicHeader;
	std::shared_ptr<Text> m_marketingHeader;
	std::shared_ptr<Text> m_thanksHeader;

	// Category text
	std::shared_ptr<Text> m_developersText;
	std::shared_ptr<Text> m_audioText;
	std::shared_ptr<Text> m_musicText;
	std::shared_ptr<Text> m_marketingText;
	std::shared_ptr<Text> m_thanksText;

	std::shared_ptr<GroupMatchmakingWidget> m_groupMatchmakingWidget;
public:
	CreditsUIState();

	void init() override;
	void destruct() override;
	void update(float dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};

