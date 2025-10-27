#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"
#include "Network.h"
#include "ObjectRoot.h"
#include "GroupMatchmakingWidget.h"
#include "CommonMenuFoundation.h"
#include "ScoreboardUI.h"
#include "AnimationObject.h"
#include "DrawableMesh.h"

class PostMatchScoreState : public StateItem, public CommonMenuFoundation, EventListener
{
private:
	std::shared_ptr<ScoreboardUI> m_scoreboard;

	enum class ScoreboardElements : uint8_t {
		Name,
		Score,
		Inventory,
		Kills,
		Deaths,
		LENGTH
	};
	struct TeamEntry {
		int teamIndex = -1;
		int bankScore = 0;
		int inventoryScore = 0;
		int kills = 0;
		int deaths = 0;
		std::vector<ServerToClient::ScoreBoardEntry> entries;
	};

	// Menu Foundation
	std::shared_ptr<Text> m_title;
	std::shared_ptr<GroupMatchmakingWidget> m_groupMatchmakingWidget;

	// Menu
	std::shared_ptr<UIGroup> m_group;

	std::shared_ptr<ObjectRoot> m_rootScene;

	std::shared_ptr<WindowPanel> m_scoreboardPanel;
	std::shared_ptr<UIGroup> m_scoreboardPanelHeader;
	std::shared_ptr<UIGroup> m_scoreboardPanelContent;
	bool m_hasInitScore = false;

	std::shared_ptr<AnimationObject> m_character;
	DrawableMesh m_eye_L;
	DrawableMesh m_eye_R;
	DrawableMesh m_hat;
	DrawableMesh m_pickaxe;

	std::shared_ptr<TextFormat> m_descriptiveTextFormat;
	std::shared_ptr<TextFormat> m_headerTextFormat;

	float m_cameraAnimTimer = 0.f;

private:
	void initScoreboard(std::vector<ServerToClient::ScoreBoardEntry> entries, bool teams);

	void setupBackgroundPanel(float2 size);
	std::shared_ptr<UIGroup> createPlayerEntry(const ServerToClient::ScoreBoardEntry& scoreEntry) const;
	std::shared_ptr<UIGroup> createTeamHeaderEntry(const TeamEntry& teamEntry) const;

	static int scoreboardEntryCompareFunction(const void* a, const void* b);
	static int teamEntryCompareFunction(const void* a, const void* b);

	Color getTeamColor(int teamIndex) const;

	void onEvent(const Event* e) override;

public:
	PostMatchScoreState();

	void init() override;
	void destruct() override;
	void update(float dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};
