#pragma once

class Profiler
{
private:
	class Recording
	{
	private:
		size_t m_count = 0;
		LONGLONG m_accumulation = 0;

		std::string m_identifier;
		LONGLONG m_elapsed; // average elapsed time

	public:
		std::string getID() const { return m_identifier; }
		LONGLONG getElapsedMicroseconds() const { return m_elapsed; }
		LONGLONG getElapsedMilliseconds() const { return m_elapsed / 1000; }
		std::string toString()
		{
			LONGLONG t = m_elapsed;
			if (t < 1000)
			{
				return std::to_string(t) + " us";
			}
			else if (t < 1000000)
			{
				LONGLONG ms = t / 1000, msRest = t / 10 - ms * 100;
				if (msRest < 10)
					return std::to_string(ms) + ".0" + std::to_string(msRest) + " ms";
				else
					return std::to_string(ms) + "." + std::to_string(msRest) + " ms";
			}
			else
			{
				LONGLONG s = t / 1000000, sRest = t / 10000 - s * 100;
				if (sRest < 10)
					return std::to_string(s) + ".0" + std::to_string(sRest) + " s";
				else
					return std::to_string(s) + "." + std::to_string(sRest) + " s";
			}
		}
		void append(LONGLONG elapsed)
		{
			m_accumulation += elapsed;
			m_count++;
		}
		void refresh()
		{
			if (m_count > 0)
			{
				m_elapsed = m_accumulation / m_count;
				m_accumulation = 0;
				m_count = 0;
			}
		}
		Recording(std::string identifier, LONGLONG elapsed)
		{
			m_identifier = identifier, m_elapsed = elapsed;
		}
	};
	class RecordingCollection : public Recording
	{
	private:
		std::vector<RecordingCollection> m_recordings;

	public:
		void clear() { m_recordings.clear(); }
		void add(std::vector<std::string>& path, const Recording& recording)
		{
			if (path.size() == 0)
			{
				for (size_t i = 0; i < m_recordings.size(); i++)
				{
					if (m_recordings[i].getID() == recording.getID())
					{
						m_recordings[i].append(recording.getElapsedMicroseconds());
						return;
					}
				}
				m_recordings.push_back(RecordingCollection(recording));
			}
			else
			{
				for (size_t i = 0; i < m_recordings.size(); i++)
				{
					if (m_recordings[i].getID() == path.back())
					{
						path.pop_back();
						m_recordings[i].add(path, recording);
						break;
					}
				}
			}
		}
		void refresh()
		{
			Recording::refresh();
			for (size_t i = 0; i < m_recordings.size(); i++)
				m_recordings[i].refresh();
		}
		void imgui_profile()
		{
			ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_None;
			if (m_recordings.size() == 0)
				flags |= ImGuiTreeNodeFlags_Leaf;
			std::string str = "";
			str += getID() + "(" + toString() + ")";
			if (ImGui::TreeNodeEx(this, flags, str.c_str()))
			{
				for (size_t i = 0; i < m_recordings.size(); i++)
					m_recordings[i].imgui_profile();
				ImGui::TreePop();
			}
		}
		RecordingCollection(std::string identifier) : Recording(identifier, 0) {}
		RecordingCollection(const Recording& recording) : Recording(recording) {}
	};

	//Used to collect timings
	struct TimeStamp
	{
		std::string m_identifier;
		LARGE_INTEGER m_stamp;
		void queryTime()
		{
			QueryPerformanceCounter(&m_stamp);
		}
		LONGLONG getElapsedMicroseconds(LARGE_INTEGER frequency)
		{
			LARGE_INTEGER end;
			QueryPerformanceCounter(&end);
			LONGLONG elapsedMicro = (end.QuadPart - m_stamp.QuadPart) * 1000000;
			return elapsedMicro / frequency.QuadPart;
		}
		Recording record(LARGE_INTEGER frequency)
		{
			return Recording(m_identifier, getElapsedMicroseconds(frequency));
		}
		TimeStamp(std::string identifier = "") { m_identifier = identifier; }
	};

	//Used for plotting
	struct ScrollingBuffer {
		int m_maxSize;
		int m_offset;
		ImVector<ImVec2> m_data;
		ScrollingBuffer(int max_size = 1000)
		{
			m_maxSize = max_size;
			m_offset = 0;
			m_data.reserve(m_maxSize);
		}
		void addPoint(float x, float y)
		{
			if (m_data.size() < m_maxSize)
			{
				m_data.push_back(ImVec2(x, y));
			}
			else
			{
				m_data[m_offset] = ImVec2(x, y);
				m_offset = (m_offset + 1) % m_maxSize;
			}
		}

	};

	static Profiler m_this;

	//Time and frame measurements
	const double TIME_REFRESH = 1.0;		// Interval between text refreshes in seconds
	const double FAST_TIME_REFRESH = 0.1;	// Interval between graph refreshes in seconds
	double m_time = 0.0;
	double m_refreshTimer = 0.0;
	double m_fastRefreshTimer = 0.0;
	double m_dt = 0.0;
	double m_fps = 0.0;
	double m_fpsSlow = 0.0;
	double m_dtMin = 1000.0;
	double m_dtMax = 0.0001;
	int m_numberOfFrames = 0;
	int m_fastNumberOfFrames = 0;

	//Buffers to store metrics over multiple refresh windows
	std::shared_ptr<ScrollingBuffer> m_vramBuffer;
	std::shared_ptr<ScrollingBuffer> m_ramPageBuffer;
	std::shared_ptr<ScrollingBuffer> m_ramUsageBuffer;
	std::shared_ptr<ScrollingBuffer> m_cpuUsageBuffer;
	std::shared_ptr<ScrollingBuffer> m_gpuUsageBuffer;
	std::shared_ptr<ScrollingBuffer> m_fpsBuffer;
	std::shared_ptr<ScrollingBuffer> m_fpsMinBuffer;
	std::shared_ptr<ScrollingBuffer> m_fpsMaxBuffer;

	//Variables for metrics in current refresh window
	float m_vramUsage = 0.0f;
	float m_ramPageUsage = 0.0f;
	float m_ramUsage = 0.0f;
	float m_gpuUsage = 0.0f;
	float m_cpuUsage = 0.0f;

	//For CPU usage measurements
	ULARGE_INTEGER m_lastCPU, m_lastSysCPU, m_lastUserCPU;
	int m_numProcessors;
	HANDLE m_currentProcess;

	//For GPU measurements
	std::shared_ptr<IDXGIAdapter4> m_idxgiAdapter;

	//Recording utilities
	LARGE_INTEGER m_frequency;
	std::list<TimeStamp> m_queue;
	RecordingCollection m_collection = RecordingCollection("PROGRAM");
	std::vector<std::string> getPathFromQueue();
	std::mutex m_mtx;

	//Benchmark variables
	double m_benchmarkStart = 0.0;
	LARGE_INTEGER m_benchmarkGameLoop;
	LARGE_INTEGER m_benchmarkUpdate;
	LARGE_INTEGER m_benchmarkDraw;
	std::vector<float> m_gameLoopTimes;
	std::vector<float> m_updateTimes;
	std::vector<float> m_drawTimes;
	float2 m_benchmarkResults[3];

	void plotMemory(float timeShown);
	void plotCpuAndGpu(float timeShown);
	void plotFps(float timeShown);

	//Simplified version of Canvas example
	void updateRamUsage();
	//Simplified version of Canvas example
	void updateVramUsage();
	//Calculate CPU usage for this process based on time spent in system and user mode
	void updateCpuUsage();
	//Get GPU usage from NvAPI. Only works with Nvidia GPUs.
	void updateGpuUsage();

	//Save the last 30 seconds of performance data
	void saveBenchmark();

	//Used for benchmark to extract specific profiler timestamps
	void checkBenchmarkStart(std::string id);

	Profiler();

public:
	static Profiler* getInstance();

	//Start a time stamp with a unique name and add it to a queue
	static void start(std::string identifier);
	//Pop the back time stamp in the queue and save its time and path. Also returns recorded time in milliseconds
	static LONGLONG stop();
	/* Clear all recordings */
	static void flush();

	void update(double dt);
	void imgui_timings();
	void imgui_graphs();

	//Start benchmark recording
	void startBenchmark();
	//Stop benchmark recording and process data
	void stopBenchmark();
	//Used for benchmark to measure specific profiler timestamps
	void benchmarkStopTimeStamp(std::string id);
	//Return results from latest benchmark
	float2* getBenchmarkResults();
};
