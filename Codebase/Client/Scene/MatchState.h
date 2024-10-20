#pragma once
#include "GameObject.h"
#include "EventListener.h"
#include "GameplayEvents.h"

class MatchState : public GameObject, EventListener
{
private:
	enum Message {
		Init,
		MatchStart
	};

	bool m_isInitialized = false;
	NetShared::LobbySettings m_lobbySettings;

	float m_matchTimer = 0.f;
	bool m_matchStarted = false;

	int m_hotspotSpawned = 0;
	int m_powerupBoxesSpawned = 0;

private:

	void generateHotspot();
	void generatePowerupBox();

	void handleMatchTimer(double dt); // call for both host and clients
	void handleGameOver(double dt);
	void handleHotspots(double dt);
	void handlePowerups(double dt);

private:
	void _draw(const float4x4& matrix) override {}
	void _update(double dt) override;

	void onInternalMessage(int type, DataStream& message) override;

	void onEvent(const Event* e) override;

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void onInitilization() override;
	void init(const NetShared::LobbySettings& lobbySettings);

	static std::vector<ServerToClient::ScoreBoardEntry> getScoreBoardEntries(Scene& scene);

	MatchState();
};
