#include "GPUProfiler.h"
#include "Graphics.h"

GPUProfiler GPUProfiler::m_this;

void GPUProfiler::createTimestampQuery(ID3D11Query** queryBuffer, D3D11_QUERY queryType)
{
	ID3D11DeviceContext* cd = Graphics::getDeviceContext();
	ID3D11Device* device = Graphics::getDevice();

	D3D11_QUERY_DESC desc;
	desc.MiscFlags = 0;
	desc.Query = queryType;// D3D11_QUERY_TIMESTAMP / D3D11_QUERY_TIMESTAMP_DISJOINT

	HRESULT res = device->CreateQuery(&desc, queryBuffer);
	if (res != S_OK)
		exit(-1);
}

GPUProfiler* GPUProfiler::getInstance()
{
    return &m_this;
}

bool GPUProfiler::init()
{

    return false;
}

void GPUProfiler::record()
{
	m_recording = true;
	m_collecting = true;
	m_gathering = true;
	m_framesQueried = 0;

	m_data_timestamp_disjoint.clear();
	m_data_timestamp_disjoint.reserve(m_framesToRecord);
	m_data_timestamp_before.clear();
	m_data_timestamp_before.reserve(m_framesToRecord);
	m_data_timestamp_after.clear();
	m_data_timestamp_after.reserve(m_framesToRecord);
}

void GPUProfiler::begin()
{
	ID3D11DeviceContext* dc = Graphics::getDeviceContext();
	if (m_gathering) {
		ID3D11Query* query;
		createTimestampQuery(&query, D3D11_QUERY::D3D11_QUERY_TIMESTAMP_DISJOINT);
		m_queries_disjoint.push_back(query);

		createTimestampQuery(&query, D3D11_QUERY::D3D11_QUERY_TIMESTAMP);
		m_queries_before.push_back(query);

		createTimestampQuery(&query, D3D11_QUERY::D3D11_QUERY_TIMESTAMP);
		m_queries_after.push_back(query);

		dc->Begin(m_queries_disjoint.back());
		dc->End(m_queries_before.back());
	}
}

void GPUProfiler::end()
{
	ID3D11DeviceContext* dc = Graphics::getDeviceContext();
	if (m_gathering) {

		dc->End(m_queries_after.back());
		dc->End(m_queries_disjoint.back());

		m_framesQueried++;
		if (m_framesQueried >= m_framesToRecord) {
			m_gathering = false; // stop collecting
		}
	}
}

bool GPUProfiler::update()
{
	bool finished = false;
	ID3D11DeviceContext* dc = Graphics::getDeviceContext();
	if (m_recording) {
		// collect
		if (m_collecting) {
			if (m_queries_disjoint.size() > 0) {
				D3D11_QUERY_DATA_TIMESTAMP_DISJOINT disjointData;
				HRESULT hrDisjoint = dc->GetData(m_queries_disjoint.front(), &disjointData, sizeof(D3D11_QUERY_DATA_TIMESTAMP_DISJOINT), 0);
				if (hrDisjoint == S_OK) {
					m_queries_disjoint.front()->Release();
					m_queries_disjoint.erase(m_queries_disjoint.begin());
					m_data_timestamp_disjoint.push_back(disjointData);
				}
			}
			if (m_queries_before.size() > 0) {
				UINT64 before;
				HRESULT hrBefore = dc->GetData(m_queries_before.front(), &before, sizeof(UINT64), 0);
				if (hrBefore == S_OK) {
					m_queries_before.front()->Release();
					m_queries_before.erase(m_queries_before.begin());
					m_data_timestamp_before.push_back(before);
				}
			}
			if (m_queries_after.size() > 0) {
				UINT64 after;
				HRESULT hrAfter = dc->GetData(m_queries_after.front(), &after, sizeof(UINT64), 0);
				if (hrAfter == S_OK) {
					m_queries_after.front()->Release();
					m_queries_after.erase(m_queries_after.begin());
					m_data_timestamp_after.push_back(after);
				}
			}

			if (!m_gathering && 
				m_queries_disjoint.size() == 0 &&
				m_queries_before.size() == 0 &&
				m_queries_after.size() == 0) {
				m_collecting = false;
			}
		}

		if (!m_collecting) {
			// finish recording session
			m_recording = false;
			finished = true;
		}
	}
	return finished;
}

bool GPUProfiler::isRecording() const
{
	return m_recording;
}

vector<double> GPUProfiler::getRecording() const
{
	vector<double> data;
	if (m_recording == false && m_framesQueried == m_framesToRecord) {
		data.reserve(m_framesToRecord);
		for (size_t i = 0; i < m_framesToRecord; i++)
		{
			if (!m_data_timestamp_disjoint[i].Disjoint) {
				double time = double(m_data_timestamp_after[i] - m_data_timestamp_before[i]) / double(m_data_timestamp_disjoint[i].Frequency);
				data.push_back(time);
			}
		}
	}
	return data;
}

float GPUProfiler::getRecordPercentage() const
{
	return (float)m_framesQueried/m_framesToRecord;
}

GPUProfiler::GPUProfiler() {

}
