#pragma once

//Queues of ID3D11Query, which get data from GPU
class GPUMeasurement
{
private:
	//Function identifier
	std::string m_identifier;

	//Number of queries that have been dispatched
	size_t m_framesQueried = 0;

	//Queue for querying multiple frames, smart pointers for smart developers
	struct TimeMeasurement {
		Microsoft::WRL::ComPtr<ID3D11Query> beforeQuery;
		UINT64 beforeData;
		Microsoft::WRL::ComPtr<ID3D11Query> afterQuery;
		UINT64 afterData;
		bool ready = false; // is ready to read data (call GetData)
		bool fetched = false;
		UINT64 frameIdx = 0;

		void begin(UINT64 _frameIdx);
		void end();

		void create();
	};
	std::queue<TimeMeasurement> m_queries; // query queue

	double m_frameAccumulation = 0; // sum of measurements
	size_t m_frameCount = 0; // total queried frames
	double m_highFrame = 0;
	double m_lowFrame = 0;

public:
	//Helper function for creating time stamps
	static bool createTimestampQuery(ID3D11Query** queryBuffer, D3D11_QUERY queryType);

	std::string getIdentifier() const;
	size_t getFrameCount() const;
	double getAverageMeasurement() const;
	double getHighMeasurement() const;
	double getLowMeasurement() const;
	size_t getQueryQueueSize() const;

	bool attemptFetchingMeasurement();
	bool handleFrameQuery(UINT64 frameIdx, const D3D11_QUERY_DATA_TIMESTAMP_DISJOINT& frameMeasureInfo);

	void begin(UINT64 _frameIdx);
	void end();

	void flushPreviousMeasurements();
	void clear();

	GPUMeasurement(std::string _name = "query");
};

