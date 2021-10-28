#pragma once
using namespace std;

class GPUProfiler
{
private:
	//Singleton for seeing time taken to perform actions on the GPU
	static GPUProfiler m_this;

	//Are we currently profiling?
	bool m_profiling = false;

	//Queues of ID3D11Query, which get data from GPU
	struct GPUQueryQueue
	{
		//Function identifier
		std::string name;

		//Number of frames we currently have saved
		int framesQueried = 0;

		//Queue for querying multiple frames, smart pointers for smart developers
		struct Queries
		{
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
	//A vector for querying different function / areas
	vector<GPUQueryQueue> m_gpuQueries; 

	//A struct which holds the none-dx11 version of the information
	struct GPUTimestamps
	{
		//Function identifier
		std::string name;

		//Vectors of the time stamps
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
	//A vector for keeping the queried time stamps
	vector<GPUTimestamps> m_gpuTimestamps;

	//The maximum number of frames we save locally
	const int m_framesToRecord = 1000;

	//Helper function for creating time stamps
	void createTimestampQuery(ID3D11Query** queryBuffer, D3D11_QUERY queryType);

	//Recursive summation of a vector for keeping the values as close to the real as possible
	double divideAndConquerSummary(std::vector<double> vectorToSummarise) const;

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
	bool update();

	//Are we currently profiling?
	bool isRecording() const;

	//Enable or disable our profiling
	void setRecording(bool);

	//Imgui
	void imgui_profile();

	//Struct which holds interesting information about each of the collected timestamps
	struct GPUTimeData
	{
		//Function identifier
		std::string name;
		//The longest, shortest and average time taken to perform the designated task
		double high, low, average;

		GPUTimeData(std::string _name = "name", double _high = 0, double _low = 0, double _average = 0)
		{
			name = _name;
			high = _high;
			low = _low;
			average = _average;
		}
	};
	//Get the interesting information from the collected timetamps
	vector<GPUTimeData> getRecording() const;

	//Hold the interesting information here
	std::vector<GPUTimeData> m_timeData;
};

