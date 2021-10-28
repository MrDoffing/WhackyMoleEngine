#pragma once
using namespace std;

class GPUProfiler
{
private:
	static GPUProfiler m_this;

	//Are we currently profiling?
	bool m_profiling = false;

	//New stuff
	struct GPUQueryQueue
	{
		std::string name;
		int framesQueried = 0;
		bool recording = true; //Are we making new queries?

		struct Queries
		{
		//Queue for querying multiple frames
			std::queue<Microsoft::WRL::ComPtr<ID3D11Query>> disjointQuery;
			std::queue<Microsoft::WRL::ComPtr<ID3D11Query>> beforeQuery;
			std::queue<Microsoft::WRL::ComPtr<ID3D11Query>> afterQuery;
		};
		Queries queries;

		GPUQueryQueue(std::string _name = "query") 
		{
			name = _name;
		}
	};
	vector<GPUQueryQueue> m_gpuQueries; //A vector for querying different areas

	struct GPUTimestamps
	{
		std::string name;

		struct TimeStamps
		{
			std::vector<D3D11_QUERY_DATA_TIMESTAMP_DISJOINT> dataTimestampDisjoint;
			std::vector<UINT64> before;
			std::vector<UINT64> after;
		};
		TimeStamps timestamps;

		GPUTimestamps(std::string _name = "timestamp")
		{
			name = _name;
		}
	};
	vector<GPUTimestamps> m_gpuTimestamps;

	const int m_framesToRecord = 1000;

	void createTimestampQuery(ID3D11Query** queryBuffer, D3D11_QUERY queryType);

	double divideAndConquerSummary(std::vector<double> vectorToSummarise) const;

	GPUProfiler();
public:
	static GPUProfiler* getInstance();

	void record();

	static void start(std::string name);
	static void stop(std::string name);
	bool update();

	bool isRecording() const;
	void setRecording(bool);
	float getRecordPercentage() const;

	void imgui_profile();

	struct GPUTimeData
	{
		std::string name;
		double high, low, average;

		GPUTimeData(std::string _name = "name", double _high = 0, double _low = 0, double _average = 0)
		{
			name = _name;
			high = _high;
			low = _low;
			average = _average;
		}
	};
	vector<GPUTimeData> getRecording() const;
	std::vector<GPUTimeData> m_timeData;
};

