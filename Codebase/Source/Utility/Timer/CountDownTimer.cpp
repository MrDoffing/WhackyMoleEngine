#include "pch.h"
#include "CountDownTimer.h"

void CountdownTimer::setDuration(double duration)
{
	m_duration = duration;
}

void CountdownTimer::stop()
{
	m_timer.reset();
	m_triggered = false;
	m_active = false;
}

void CountdownTimer::start()
{
	m_timer.reset();
	m_triggered = false;
	m_active = true;
}

void CountdownTimer::start(double duration)
{
	setDuration(duration);
	start();
}

void CountdownTimer::setLooping(bool looping)
{
	m_looping = looping;
}

// comment: Be careful of updating twice in an update, in a looping timer this will reset m_triggered.
bool CountdownTimer::update()
{
	if (!m_active)
		return m_triggered;

	m_timer.update();
	m_triggered = m_duration < m_timer.getTimePassed();
	if (m_triggered)
	{
		m_active = m_looping;
		if (m_looping)
			m_timer.reset();
	}
	return m_triggered;
}

double CountdownTimer::getDuration() const
{
	return m_duration;
}

bool CountdownTimer::getTriggered() const
{
	return m_triggered;
}

bool CountdownTimer::getActive() const
{
	return m_active;
}

double CountdownTimer::getTimePassed() const
{
	return m_timer.getTimePassed();
}

// get time passed as fraction of the duration
double CountdownTimer::getTimeFrac() const
{
	return m_timer.getTimePassed() / m_duration;
}

// stop the timer and set triggered as true. 
// useful for cooldowns that should start on
void CountdownTimer::stopAsFinished()
{
	stop();
	m_triggered = true;
}

CountdownTimer::CountdownTimer(double duration, bool looping, bool activeOnStart)
	:m_duration(duration), m_active(activeOnStart), m_looping(looping)
{
}

//////////////// CallBackTimer ////////////////////////////

void CallbackTimer::setDuration(double duration)
{
	m_timer.setDuration(duration);
}

void CallbackTimer::setlooping(bool looping)
{
	m_timer.setLooping(looping);
	m_looping = looping;
}

void CallbackTimer::setCallback(Callback cb)
{
	m_callback = cb;
}

void CallbackTimer::start()
{
	m_active = true;
	m_timer.start();
}

void CallbackTimer::stop()
{
	m_active = false;
	m_timer.stop();
}

bool CallbackTimer::update()
{
	if (!m_active)
		return m_timer.getTriggered();

	if (m_timer.update())
	{
		m_active = m_looping;
		if (m_callback)
			m_callback();
	}
	return m_timer.getTriggered();
}

float CallbackTimer::getDuration() const
{
	return (float)m_timer.getDuration();
}


CallbackTimer::CallbackTimer(double duration, bool looping, Callback cb)
	: m_callback(cb), m_looping(looping)
{
	setDuration(duration);
	setlooping(looping);
	m_timer.start();
}

CallbackTimer::CallbackTimer()
{
}



///////////////// Cooldown /////////////////////

bool CooldownTimer::isFull() const
{
	return m_timer.getTriggered();
}

float CooldownTimer::getFrac() const
{
	return (float)m_timer.getTimeFrac();
}

float CooldownTimer::getDuration() const
{
	return (float)m_timer.getDuration();
}

void CooldownTimer::consume()
{
	m_timer.start();
}

bool CooldownTimer::tryConsume()
{
	if (isFull())
	{
		m_timer.start();
		return true;
	}
	return false;
}

bool CooldownTimer::update()
{
	return m_timer.update();
}

CooldownTimer::CooldownTimer(float duration)
{
	m_timer.setDuration(duration);
	m_timer.stopAsFinished();
}