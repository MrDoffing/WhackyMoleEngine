#include "pch.h"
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

double GPUProfiler::divideAndConquerSummary(std::vector<double> vectorToSummarise) const
{
	double summary = 0;
	if (vectorToSummarise.size() > 3)
	{
		std::vector<double> firstHalf;
		std::vector<double> secondHalf;
		for (size_t i = 0; i < vectorToSummarise.size() / 2; i++)
		{
			firstHalf.push_back(vectorToSummarise.at(i));
		}
		for (size_t i = vectorToSummarise.size() / 2; i < vectorToSummarise.size(); i++)
		{
			secondHalf.push_back(vectorToSummarise.at(i));
		}
		summary = divideAndConquerSummary(firstHalf) + divideAndConquerSummary(secondHalf);
	}
	else
	{
		for (size_t i = 0; i < vectorToSummarise.size(); i++)
		{
			summary += vectorToSummarise.at(i);
		}
	}
	return summary;
}

GPUProfiler* GPUProfiler::getInstance()
{
	return &m_this;
}

void GPUProfiler::record()
{
	m_profiling = true;

	//Clear current vectors
	for (size_t i = 0; i < m_gpuQueries.size(); i++)
	{
		while (!m_gpuQueries.at(i).queries.disjointQuery.empty())
		{
			m_gpuQueries.at(i).queries.disjointQuery.front()->Release();
			m_gpuQueries.at(i).queries.disjointQuery.pop();
		}
		while (!m_gpuQueries.at(i).queries.beforeQuery.empty())
		{
			m_gpuQueries.at(i).queries.beforeQuery.front()->Release();
			m_gpuQueries.at(i).queries.beforeQuery.pop();
		}
		while (!m_gpuQueries.at(i).queries.afterQuery.empty())
		{
			m_gpuQueries.at(i).queries.afterQuery.front()->Release();
			m_gpuQueries.at(i).queries.afterQuery.pop();
		}
	}
	m_gpuQueries.clear();

	for (size_t i = 0; i < m_gpuTimestamps.size(); i++)
	{
		m_gpuTimestamps.at(i).timestamps.dataTimestampDisjoint.clear();
		m_gpuTimestamps.at(i).timestamps.before.clear();
		m_gpuTimestamps.at(i).timestamps.after.clear();
	}
	m_gpuTimestamps.clear();
}

void GPUProfiler::begin(std::string name)
{
	ID3D11DeviceContext* dc = Graphics::getDeviceContext();
	if (m_profiling) //Are we profiling
	{
		bool found = false;
		for (size_t i = 0; i < m_gpuQueries.size(); i++)
		{
			if (m_gpuQueries.at(i).name == name)
			{
				found = true;
				if (m_gpuQueries.at(i).recording) //Is this functioned being recorded?
				{
					Microsoft::WRL::ComPtr<ID3D11Query> newDisjointQuery;
					createTimestampQuery(newDisjointQuery.GetAddressOf(), D3D11_QUERY::D3D11_QUERY_TIMESTAMP_DISJOINT);
					m_gpuQueries.at(i).queries.disjointQuery.push(newDisjointQuery);

					Microsoft::WRL::ComPtr<ID3D11Query> newBeforeQuery;
					createTimestampQuery(newBeforeQuery.GetAddressOf(), D3D11_QUERY::D3D11_QUERY_TIMESTAMP);
					m_gpuQueries.at(i).queries.beforeQuery.push(newBeforeQuery);

					Microsoft::WRL::ComPtr<ID3D11Query> newAfterQuery;
					createTimestampQuery(newAfterQuery.GetAddressOf(), D3D11_QUERY::D3D11_QUERY_TIMESTAMP);
					m_gpuQueries.at(i).queries.afterQuery.push(newAfterQuery);

					dc->Begin(m_gpuQueries.at(i).queries.disjointQuery.back().Get());
					dc->End(m_gpuQueries.at(i).queries.beforeQuery.back().Get());

					if (m_gpuQueries.at(i).framesQueried >= m_framesToRecord)
					{
						m_gpuQueries.at(i).recording = false;
					}

					break;
				}
			}
		}
		if (!found)
		{
			m_gpuQueries.push_back(GPUQueryQueue(name));

			Microsoft::WRL::ComPtr<ID3D11Query> newDisjointQuery;
			createTimestampQuery(newDisjointQuery.GetAddressOf(), D3D11_QUERY::D3D11_QUERY_TIMESTAMP_DISJOINT);
			m_gpuQueries.back().queries.disjointQuery.push(newDisjointQuery);

			Microsoft::WRL::ComPtr<ID3D11Query> newBeforeQuery;
			createTimestampQuery(newBeforeQuery.GetAddressOf(), D3D11_QUERY::D3D11_QUERY_TIMESTAMP);
			m_gpuQueries.back().queries.beforeQuery.push(newBeforeQuery);

			Microsoft::WRL::ComPtr<ID3D11Query> newAfterQuery;
			createTimestampQuery(newAfterQuery.GetAddressOf(), D3D11_QUERY::D3D11_QUERY_TIMESTAMP);
			m_gpuQueries.back().queries.afterQuery.push(newAfterQuery);

			dc->Begin(m_gpuQueries.back().queries.disjointQuery.back().Get());
			dc->End(m_gpuQueries.back().queries.beforeQuery.back().Get());

			m_gpuTimestamps.push_back(GPUTimestamps(name));
		}
	}
}

void GPUProfiler::end(std::string name)
{
	ID3D11DeviceContext* dc = Graphics::getDeviceContext();
	for (size_t i = 0; i < m_gpuQueries.size(); i++)
	{
		if (m_gpuQueries.at(i).name == name)
		{
			if (!m_gpuQueries.at(i).queries.afterQuery.empty() && !m_gpuQueries.at(i).queries.disjointQuery.empty())
			{
				dc->End(m_gpuQueries.at(i).queries.afterQuery.front().Get());
				dc->End(m_gpuQueries.at(i).queries.disjointQuery.front().Get());
				m_gpuQueries.at(i).framesQueried++;

				break;
			}
		}
	}
}
bool GPUProfiler::update()
{
	bool finished = true;
	ID3D11DeviceContext* dc = Graphics::getDeviceContext();
	if (m_profiling)
	{
		for (size_t i = 0; i < m_gpuQueries.size(); i++)
		{

			if (!m_gpuQueries.at(i).queries.disjointQuery.empty())
			{
				D3D11_QUERY_DATA_TIMESTAMP_DISJOINT disjointData;
				HRESULT hrDisjoint = dc->GetData(m_gpuQueries.at(i).queries.disjointQuery.front().Get(), &disjointData, sizeof(D3D11_QUERY_DATA_TIMESTAMP_DISJOINT), 0);
				if (hrDisjoint == S_OK)
				{
					m_gpuQueries.at(i).queries.disjointQuery.front()->Release();
					m_gpuQueries.at(i).queries.disjointQuery.pop();

					m_gpuTimestamps.at(i).timestamps.dataTimestampDisjoint.push_back(disjointData);
				}
			}
			else if (finished)
			{
				finished = false;
			}

			if (!m_gpuQueries.at(i).queries.beforeQuery.empty())
			{
				UINT64 before;
				HRESULT hrBefore = dc->GetData(m_gpuQueries.at(i).queries.beforeQuery.front().Get(), &before, sizeof(UINT64), 0);
				if (hrBefore == S_OK)
				{
					m_gpuQueries.at(i).queries.beforeQuery.front()->Release();
					m_gpuQueries.at(i).queries.beforeQuery.pop();

					m_gpuTimestamps.at(i).timestamps.before.push_back(before);
				}
			}
			else if (finished)
			{
				finished = false;
			}

			if (!m_gpuQueries.at(i).queries.afterQuery.empty())
			{
				UINT64 after;
				HRESULT hrAfter = dc->GetData(m_gpuQueries.at(i).queries.afterQuery.front().Get(), &after, sizeof(UINT64), 0);
				if (hrAfter == S_OK)
				{
					m_gpuQueries.at(i).queries.afterQuery.front()->Release();
					m_gpuQueries.at(i).queries.afterQuery.pop();

					m_gpuTimestamps.at(i).timestamps.after.push_back(after);
				}
			}
			else if (finished)
			{
				finished = false;
			}
		}
		if (finished)
		{
			m_profiling = false; //If no queues have any work left stop the GPU profiler
		}
	}
	return finished;
}

bool GPUProfiler::isRecording() const
{
	return m_profiling;
}

vector<GPUProfiler::GPUTimeData> GPUProfiler::getRecording() const
{
	vector<GPUTimeData> data;
	if (m_profiling == false)
	{
		for (size_t i = 0; i < m_gpuTimestamps.size(); i++)
		{
			double low = 0;
			double high = 0;
			std::vector<double> averageVector;

			for (size_t i = 0; i < m_gpuTimestamps.at(i).timestamps.dataTimestampDisjoint.size() &&
				i < m_gpuTimestamps.at(i).timestamps.before.size() &&
				i < m_gpuTimestamps.at(i).timestamps.after.size(); i++)
			{
				double time = double(m_gpuTimestamps.at(i).timestamps.after.at(i) - m_gpuTimestamps.at(i).timestamps.before.at(i)) / double(m_gpuTimestamps.at(i).timestamps.dataTimestampDisjoint.at(i).Frequency);

				if (time < low || low == 0)
				{
					low = time;
				}
				if (time > high || high == 0)
				{
					high = time;
				}
				averageVector.push_back(time);
			}

			data.push_back(GPUTimeData(m_gpuTimestamps.at(i).name, high, low, divideAndConquerSummary(averageVector) / averageVector.size()));
		}
	}
	return data;
}

float GPUProfiler::getRecordPercentage() const
{
	float maxFrames = 0;
	float recordedFrames = 0;
	for (size_t i = 0; i < m_gpuQueries.size(); i++)
	{
		maxFrames += m_framesToRecord;
		recordedFrames += m_gpuQueries.at(i).framesQueried;
	}
	return (float)recordedFrames / maxFrames;
}

GPUProfiler::GPUProfiler() {

}
