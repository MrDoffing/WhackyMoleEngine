#pragma once
#include "SoundData.h"

class SoundEvent
{
public:
	virtual bool update(double dt) = 0;
};

class FadeIn : public SoundEvent
{
private:
	std::weak_ptr<SoundData> m_data;
	double m_timer = 0, m_timerMax = 0;

public:
	FadeIn(std::weak_ptr<SoundData> soundData, double time);
	bool update(double dt) override;
};

class FadeOut : public SoundEvent
{
private:
	std::weak_ptr<SoundData> m_data;
	double m_timer = 0, m_timerMax = 0;

public:
	FadeOut(std::weak_ptr<SoundData> soundData, double time);
	bool update(double dt) override;
};

