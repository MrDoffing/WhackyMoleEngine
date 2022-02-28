#pragma once
#include "GPUMeasurement.h"

class GPUProfiler
{
private:
	//Singleton for seeing time taken to perform actions on the GPU
	static GPUProfiler m_this;

	bool m_profiling = false; // is measureing

	double m_timer = 0; // handles reset timer
	double m_cycleReset = 1.f; // seconds until reset
	
	//A vector for querying different function / areas
	std::vector<GPUMeasurement> m_gpuQueries;

	// Latest Metrics
	struct MeasurementMetric {
		std::string identifier = "";
		double averageMeasurement = 0;
		double highMeasurement = 0;
		double lowMeasurement = 0;
		size_t frameCount = 0;
	};
	std::vector<MeasurementMetric> m_metrics;

private: // PRIVATE FUNCTIONS

	//... Secret function, no peeking
	GPUProfiler();
public:
	//Singleton get
	static GPUProfiler* getInstance();

	//Remove the currently saved data and start querying the GPU
	void record();

	//Starts a query for timestamps on the GPU
	static void start(std::string name);

	//Ends a query, finding the latter timestamp on the GPU
	static void stop(std::string name);

	//Update and try to get info from queries
	void update(double dt);

	//Are we currently profiling?
	bool isRecording() const;

	//Enable or disable our profiling
	void setRecording(bool);

	//Imgui
	void imgui_profile();
};

