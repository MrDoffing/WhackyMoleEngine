#include "pch.h"
#include "SoundEvents.h"

FadeIn::FadeIn(std::weak_ptr<SoundData> soundData, double time)
{
	std::shared_ptr<SoundData> data = soundData.lock();
	if (data) 
	{
		m_data = data;
		m_timerMax = time;
		m_timer = m_timerMax;
	}
}

bool FadeIn::update(double dt)
{
	bool eventDone = false;

	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
	{
		m_timer = Clamp<double>(m_timer - dt, 0, m_timerMax);
		float volume = 1 - (float)(m_timer / m_timerMax);
		data->volume *= volume;

		if (m_timer <= 0.0f)
			eventDone = true;
	}
	else
		eventDone = true;

	return eventDone;
}

FadeOut::FadeOut(std::weak_ptr<SoundData> soundData, double time)
{
	std::shared_ptr<SoundData> data = soundData.lock();
	if (data)
	{
		m_data = data;
		m_timerMax = time;
		m_timer = m_timerMax;
	}
}

bool FadeOut::update(double dt)
{
	bool eventDone = false;

	std::shared_ptr<SoundData> data = m_data.lock();
	if (data)
	{
		m_timer = Clamp<double>(m_timer - dt, 0, m_timerMax);
		float volume = (float)(m_timer / m_timerMax);
		data->volume *= volume;

		if (m_timer <= 0.0f)
			eventDone = true;
	}
	else
		eventDone = true;

	return eventDone;
}
