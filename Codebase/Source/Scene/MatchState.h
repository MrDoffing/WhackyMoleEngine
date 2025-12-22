#pragma once
#include "GameObject.h"
#include "EventListener.h"
#include "GameplayEvents.h"
#include "LobbyCommon.h"

class MatchState : public GameObject, EventListener
{
private:
	enum Message {
		Init,
		MatchStart,
		MatchEnd,
	};

	bool m_isInitialized = false;
	LobbySettings m_lobbySettings;
	std::vector<LobbyTeamInfo> m_teamsInfo;

	float m_matchTimer = 0.f;
	enum class MatchStateType {
		Waiting,
		Playing,
		Ended
	} m_matchStateType = MatchStateType::Waiting;

	int m_hotspotSpawned = 0;
	int m_powerupBoxesSpawned = 0;

private:

	void generateHotspot();
	void generatePowerupBox();

	void handleMatchTimer(float dt); // call for both host and clients
	void handleGameOver(float dt);
	void handleHotspots(float dt);
	void handlePowerups(float dt);

	void onMatchStart();
	void onMatchEnd();

private:
	void _draw(const float4x4& matrix) override {}
	void _update(float dt) override;

	void onInternalMessage(int type, DataStream& message) override;

	void onEvent(const Event* e) override;

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void onInitilization() override;
	void init(const LobbySettings& lobbySettings, std::vector<LobbyTeamInfo> teamsInfo);

	// Returns scoreboard info. Is sorted on winning player.
	static std::vector<ServerToClient::ScoreboardEntry> getScoreboardEntries(Scene& scene);
	// Returns scoreboard info. Is sorted on winning team.
	static std::vector<ServerToClient::ScoreboardTeamEntry> getScoreboardTeamEntries(Scene& scene);

	MatchState();
};
