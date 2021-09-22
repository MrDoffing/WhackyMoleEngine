#include "pch.h"
#include "Timer.h"

Timer::Timer() 
{ 
	reset(); 
}

void Timer::update() 
{
	LARGE_INTEGER time;
	QueryPerformanceCounter(&time);
	m_delta_microseconds = time.QuadPart - m_time.QuadPart;
	m_delta_microseconds *= MICROSECONDS_IN_SECONDS;
	m_delta_microseconds = m_delta_microseconds / m_frequency.QuadPart;
	
	m_total_microseconds = time.QuadPart - m_init.QuadPart;
	m_total_microseconds *= MICROSECONDS_IN_SECONDS;
	m_total_microseconds = m_total_microseconds / m_frequency.QuadPart;
	m_time = time;

	if (m_delta_microseconds > MICROSECONDS_IN_SECONDS)
		m_delta_microseconds = LONGLONG(0); // remove frame spikes
}

double Timer::getTimePassed() const 
{
	return (double)m_total_microseconds / MICROSECONDS_IN_SECONDS;
}

double Timer::getTimePassedAsMilliseconds() const 
{
	return getTimePassed() * MILLISECONDS_IN_SECONDS;
}

void Timer::reset() 
{
	QueryPerformanceFrequency(&m_frequency);
	QueryPerformanceCounter(&m_init);
	m_time = m_init;
	m_delta_microseconds = 0;
	m_total_microseconds = 0;
}


double Timer::getDt() 
{ 
	return (double)m_delta_microseconds / MICROSECONDS_IN_SECONDS; 
}

std::string Timer::getTimeToString() 
{ 
	return std::to_string(getTimePassed()); 
}