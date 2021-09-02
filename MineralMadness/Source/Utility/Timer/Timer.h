#pragma once
#include <iostream>
#include <string>
#include <Windows.h>

using namespace std;

#define MICROSECONDS_IN_SECONDS LONGLONG(1000000)
#define MILLISECONDS_IN_SECONDS LONGLONG(1000)

class Timer {
public:
	Timer();
	void update();
	double getTimePassed() const;
	double getTimePassedAsMilliseconds() const;
	string getTimeToString();
	double getDt();
	void reset();

private:
	LARGE_INTEGER m_frequency;
	LARGE_INTEGER m_init;
	LARGE_INTEGER m_time;
	LONGLONG m_delta_microseconds;
	LONGLONG m_total_microseconds;
	
	//const LONGLONG MICROSECONDS_IN_SECONDS = (LONGLONG)1000000;
	//const LONGLONG MILLISECONDS_IN_SECONDS = (LONGLONG)1000;
};
