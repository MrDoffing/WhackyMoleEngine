#pragma once
#include <d3d11.h>
#include <vector>
#include <string>

using namespace std;

class GPUProfiler
{
private:
	static GPUProfiler m_this;

	vector<ID3D11Query*> m_queries_disjoint;
	vector<ID3D11Query*> m_queries_before;
	vector<ID3D11Query*> m_queries_after;

	vector<D3D11_QUERY_DATA_TIMESTAMP_DISJOINT> m_data_timestamp_disjoint;
	vector<UINT64> m_data_timestamp_before;
	vector<UINT64> m_data_timestamp_after;

	const int m_framesToRecord = 1000;
	int m_framesQueried = 0;
	bool m_recording = false;
	bool m_collecting = false;
	bool m_gathering = false;

	void createTimestampQuery(ID3D11Query** queryBuffer, D3D11_QUERY queryType);

	GPUProfiler();
public:
	static GPUProfiler* getInstance();

	bool init();

	void record();

	void begin();
	void end();

	bool update();

	bool isRecording() const;
	vector<double> getRecording() const;
	float getRecordPercentage() const;

};

