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

	void handleMatchTimer(double dt); // call for both host and clients
	void handleGameOver(double dt);
	void handleHotspots(double dt);
	void handlePowerups(double dt);

	void onMatchStart();
	void onMatchEnd();

private:
	void _draw(const float4x4& matrix) override {}
	void _update(double dt) override;

	void onInternalMessage(int type, DataStream& message) override;

	void onEvent(const Event* e) override;

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void onInitilization() override;
	void init(const LobbySettings& lobbySettings);

	static std::vector<ServerToClient::ScoreBoardEntry> getScoreBoardEntries(Scene& scene);

	MatchState();
};
