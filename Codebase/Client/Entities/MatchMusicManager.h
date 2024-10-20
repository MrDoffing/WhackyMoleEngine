#pragma once
#include "GameObject.h"
#include "Sound.h"
#include "EventListener.h"

// Order decides priority (lowest priority first)
enum class TrackType : uint8_t {
	Walking,
	Larry,
	Battle,
	Death,
	LENGTH
};
enum class TrackMode : uint8_t {
	Main,
	Hurry,
	LENGTH
};

class MatchMusicManager : public GameObject, public EventListener
{
private:
	struct Track {
		Sound mainTrack;
		Sound hurryTrack;
		bool requested = false;
		bool timed = false;
		float timer = 0.f;
		void update(double dt) {
			if (timed) {
				timer = max(timer - (float)dt, 0.f);
				if (timer <= 0.f) {
					timed = false;
					requested = false;
				}
			}
		}
	};
	std::array<Track, (uint8_t)TrackType::LENGTH> m_tracks;
	TrackType m_currentTrack = TrackType::Walking;
	TrackMode m_currentTrackMode = TrackMode::Main;

	// Transition vars
	const float m_transitionTime = 1.5f;

	const float m_hurryTimeThreshold = 60.f; // remaining match time until hurry mode is initiated
	bool m_matchAlmostOver = false;

private:
	void _draw(const float4x4& matrix) override {}
	void _update(double dt) override;

	void onEvent(const Event* e) override;

	void switchTrack(TrackType track);
	Track& getTrack(TrackType type);

	bool isAnyCloseToWinning() const;

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void switchTrackMode(TrackMode mode);
	void requestTrack(TrackType track, bool request);
	void requestTrack_withTimer(TrackType track, float timer);

	void init();

	MatchMusicManager();
	~MatchMusicManager();
};
