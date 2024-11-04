#pragma once
#include "Timer.h"

// simple countdown. 
// does not support pausing and resuming timer.
class CountdownTimer
{
public:
	void stop();
	void start();
	void start(double duration);
	void setDuration(double duration);
	void setLooping(bool looping);

	bool update();
	double getDuration() const;
	bool getTriggered() const;
	bool getActive() const;
	double getTimePassed() const;
	double getTimeFrac() const;
	void stopAsFinished();

	CountdownTimer(double duration = 0.0, bool looping = false, bool active = false);
private:
	Timer m_timer;
	double m_duration = 0.0;	// in seconds
	bool m_looping = false;
	bool m_triggered = false;	// true if triggered fast update
	bool m_active = false;		// currently updating
};

class CallbackTimer
{
public:
	using Callback = std::function<void()>;
	void setDuration(double duration);
	void setlooping(bool looping);
	void setCallback(Callback cb);
	void start();
	void stop();
	bool update();
	float getDuration() const;
	CallbackTimer(double duration, bool looping, Callback cb);
	CallbackTimer();
private:
	CountdownTimer m_timer;
	bool m_looping = false;
	bool m_active = false;		// currently updating

	Callback m_callback;
};

class CooldownTimer
{
public:
	bool isFull() const;
	float getFrac() const;
	float getDuration() const;

	void consume();
	bool tryConsume();
	bool update();

	CooldownTimer(float duration);

private:
	CountdownTimer m_timer;
};