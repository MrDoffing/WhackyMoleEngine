#include "pch.h"
#include "GPUProfiler.h"
#include "Graphics.h"
#include "Profiler.h"

GPUProfiler GPUProfiler::m_this;

void GPUProfiler::createTimestampQuery(ID3D11Query** queryBuffer, D3D11_QUERY queryType)
{
	ID3D11Device* device = Graphics::getDevice();

	D3D11_QUERY_DESC desc;
	desc.MiscFlags = 0;
	desc.Query = queryType;// D3D11_QUERY_TIMESTAMP / D3D11_QUERY_TIMESTAMP_DISJOINT

	HRESULT res = device->CreateQuery(&desc, queryBuffer);
	if (res != S_OK)
		exit(-1);
}

double GPUProfiler::divideAndConquerSummary(const std::vector<double>& vectorToSummarise) const
{
	double summary = 0;
	if (vectorToSummarise.size() > 3)
	{
		std::vector<double> firstHalf;
		firstHalf.reserve(vectorToSummarise.size() / 2);
		std::vector<double> secondHalf;
		secondHalf.reserve(vectorToSummarise.size() / 2);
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
	//for (size_t i = 0; i < m_gpuQueries.size(); i++)
	//{
	//	while (!m_gpuQueries.at(i).queries.disjointQuery.empty())
	//	{
	//		m_gpuQueries.at(i).queries.disjointQuery.front()->Release();
	//		m_gpuQueries.at(i).queries.disjointQuery.pop();
	//	}
	//	while (!m_gpuQueries.at(i).queries.beforeQuery.empty())
	//	{
	//		m_gpuQueries.at(i).queries.beforeQuery.front()->Release();
	//		m_gpuQueries.at(i).queries.beforeQuery.pop();
	//	}
	//	while (!m_gpuQueries.at(i).queries.afterQuery.empty())
	//	{
	//		m_gpuQueries.at(i).queries.afterQuery.front()->Release();
	//		m_gpuQueries.at(i).queries.afterQuery.pop();
	//	}
	//}
	m_gpuQueries.clear();

	for (size_t i = 0; i < m_gpuTimestamps.size(); i++)
	{
		m_gpuTimestamps.at(i).timestamps.dataTimestampDisjoint.clear();
		m_gpuTimestamps.at(i).timestamps.before.clear();
		m_gpuTimestamps.at(i).timestamps.after.clear();
	}
	m_gpuTimestamps.clear();
}

void GPUProfiler::start(std::string name)
{
	if (!m_this.m_profiling) // return if not profiling
		return;

	// find query
	int idx = -1;
	for (size_t i = 0; i < m_this.m_gpuQueries.size(); i++)
		if (m_this.m_gpuQueries.at(i).name == name)
			idx = i;
	if (idx == -1) {
		// didnt find
		m_this.m_gpuQueries.push_back(GPUQueryQueue(name));
		m_this.m_gpuTimestamps.push_back(GPUTimestamps(name));
		idx = m_this.m_gpuQueries.size() - 1;
	}

	// limit size
	if (m_this.m_gpuQueries.at(idx).queries.size() == m_this.m_framesToRecord)
		m_this.m_gpuQueries.at(idx).queries.pop();

	// create queries
	m_this.m_gpuQueries[idx].queries.push(GPUProfiler::GPUQueryQueue::TimeMeasurement());
	m_this.m_gpuQueries[idx].queries.back().create();
	m_this.m_gpuQueries[idx].weight++;

	// begin measure
	Graphics3D::Begin(m_this.m_gpuQueries[idx].queries.back().disjointQuery.Get());
	Graphics3D::End(m_this.m_gpuQueries[idx].queries.back().beforeQuery.Get());



	//if (m_this.m_profiling) //Are we profiling
	//{
	//	bool found = false;
	//	for (size_t i = 0; i < m_this.m_gpuQueries.size(); i++)
	//	{
	//		if (m_this.m_gpuQueries.at(i).name == name)
	//		{
	//			found = true;

	//			m_this.m_gpuQueries.at(i).weight++;

	//			if (m_this.m_gpuQueries.at(i).queries.disjointQuery.size() == m_this.m_framesToRecord)
	//				m_this.m_gpuQueries.at(i).queries.disjointQuery.pop();
	//			Microsoft::WRL::ComPtr<ID3D11Query> newDisjointQuery;
	//			m_this.createTimestampQuery(newDisjointQuery.GetAddressOf(), D3D11_QUERY::D3D11_QUERY_TIMESTAMP_DISJOINT);
	//			m_this.m_gpuQueries.at(i).queries.disjointQuery.push(newDisjointQuery);

	//			if (m_this.m_gpuQueries.at(i).queries.beforeQuery.size() == m_this.m_framesToRecord)
	//				m_this.m_gpuQueries.at(i).queries.beforeQuery.pop();
	//			Microsoft::WRL::ComPtr<ID3D11Query> newBeforeQuery;
	//			m_this.createTimestampQuery(newBeforeQuery.GetAddressOf(), D3D11_QUERY::D3D11_QUERY_TIMESTAMP);
	//			m_this.m_gpuQueries.at(i).queries.beforeQuery.push(newBeforeQuery);

	//			if (m_this.m_gpuQueries.at(i).queries.afterQuery.size() == m_this.m_framesToRecord)
	//				m_this.m_gpuQueries.at(i).queries.afterQuery.pop();
	//			Microsoft::WRL::ComPtr<ID3D11Query> newAfterQuery;
	//			m_this.createTimestampQuery(newAfterQuery.GetAddressOf(), D3D11_QUERY::D3D11_QUERY_TIMESTAMP);
	//			m_this.m_gpuQueries.at(i).queries.afterQuery.push(newAfterQuery);

	//			Graphics3D::Begin(m_this.m_gpuQueries.at(i).queries.disjointQuery.back().Get());
	//			Graphics3D::End(m_this.m_gpuQueries.at(i).queries.beforeQuery.back().Get());

	//			break;
	//		}
	//	}
	//	if (!found)
	//	{
	//		m_this.m_gpuQueries.push_back(GPUQueryQueue(name));

	//		m_this.m_gpuQueries.back().weight++;

	//		Microsoft::WRL::ComPtr<ID3D11Query> newDisjointQuery;
	//		m_this.createTimestampQuery(newDisjointQuery.GetAddressOf(), D3D11_QUERY::D3D11_QUERY_TIMESTAMP_DISJOINT);
	//		m_this.m_gpuQueries.back().queries.disjointQuery.push(newDisjointQuery);

	//		Microsoft::WRL::ComPtr<ID3D11Query> newBeforeQuery;
	//		m_this.createTimestampQuery(newBeforeQuery.GetAddressOf(), D3D11_QUERY::D3D11_QUERY_TIMESTAMP);
	//		m_this.m_gpuQueries.back().queries.beforeQuery.push(newBeforeQuery);

	//		Microsoft::WRL::ComPtr<ID3D11Query> newAfterQuery;
	//		m_this.createTimestampQuery(newAfterQuery.GetAddressOf(), D3D11_QUERY::D3D11_QUERY_TIMESTAMP);
	//		m_this.m_gpuQueries.back().queries.afterQuery.push(newAfterQuery);

	//		Graphics3D::Begin(m_this.m_gpuQueries.back().queries.disjointQuery.back().Get());
	//		Graphics3D::End(m_this.m_gpuQueries.back().queries.beforeQuery.back().Get());

	//		m_this.m_gpuTimestamps.push_back(GPUTimestamps(name));
	//	}
	//}
}

void GPUProfiler::stop(std::string name)
{
	for (size_t i = 0; i < m_this.m_gpuQueries.size(); i++)
	{
		if (m_this.m_gpuQueries.at(i).name == name)
		{
			if (!m_this.m_gpuQueries.at(i).queries.empty())
			{
				m_this.m_gpuQueries.at(i).weight--;

				Graphics3D::End(m_this.m_gpuQueries.at(i).queries.back().afterQuery.Get());
				Graphics3D::End(m_this.m_gpuQueries.at(i).queries.back().disjointQuery.Get());
				m_this.m_gpuQueries.at(i).queries.back().ready = true;
				m_this.m_gpuQueries.at(i).framesQueried++;

				break;
			}
		}
	}
}
bool GPUProfiler::update()
{
	bool finished = true;

	if (m_profiling && !m_gpuQueries.empty())
	{
		for (size_t i = 0; i < m_gpuQueries.size(); i++)
		{

			if (!m_gpuQueries.at(i).queries.empty() && m_gpuQueries.at(i).queries.front().ready)
			{
				finished = false;

				GPUProfiler::GPUQueryQueue::TimeMeasurement& measurement = m_gpuQueries.at(i).queries.front();
				if (measurement.disjointQuery.Get()) {
					HRESULT hr = Graphics3D::GetData(measurement.disjointQuery.Get(), &measurement.disjointData, sizeof(D3D11_QUERY_DATA_TIMESTAMP_DISJOINT), 0);
					if (hr == S_OK)
						measurement.disjointQuery.Reset();
				}
				if (measurement.beforeQuery.Get()) {
					HRESULT hr = Graphics3D::GetData(measurement.beforeQuery.Get(), &measurement.beforeData, sizeof(UINT64), 0);
					if (hr == S_OK)
						measurement.beforeQuery.Reset();
				}
				if (measurement.afterQuery.Get()) {
					HRESULT hr = Graphics3D::GetData(measurement.afterQuery.Get(), &measurement.afterData, sizeof(UINT64), 0);
					if (hr == S_OK)
						measurement.afterQuery.Reset();
				}

				if (measurement.disjointQuery.Get() == nullptr &&
					measurement.beforeQuery.Get() == nullptr &&
					measurement.afterQuery.Get() == nullptr)
				{
					// calc time
					if (!measurement.disjointData.Disjoint) { // is valid
						double time = (double)(measurement.afterData - measurement.beforeData) / measurement.disjointData.Frequency; // microseconds

						if (m_gpuTimestamps.at(i).measurements.size() == m_framesToRecord)
							m_gpuTimestamps.at(i).measurements.erase(m_gpuTimestamps.at(i).measurements.begin());
						m_gpuTimestamps.at(i).measurements.push_back(time);
					}
					// remove
					m_gpuQueries.at(i).queries.pop();
				}
			}
		}
	}

	/*if (m_profiling && !m_gpuQueries.empty())
	{
		for (size_t i = 0; i < m_gpuQueries.size(); i++)
		{

			if (!m_gpuQueries.at(i).queries.disjointQuery.empty())
			{
				finished = false;
				D3D11_QUERY_DATA_TIMESTAMP_DISJOINT disjointData;
				HRESULT hrDisjoint = Graphics3D::GetData(m_gpuQueries.at(i).queries.disjointQuery.front().Get(), &disjointData, sizeof(D3D11_QUERY_DATA_TIMESTAMP_DISJOINT), 0);
				if (hrDisjoint == S_OK)
				{
					m_gpuQueries.at(i).queries.disjointQuery.front()->Release();
					m_gpuQueries.at(i).queries.disjointQuery.pop();

					if (m_gpuTimestamps.at(i).timestamps.dataTimestampDisjoint.size() == m_framesToRecord)
					{
						m_gpuTimestamps.at(i).timestamps.dataTimestampDisjoint.erase(m_gpuTimestamps.at(i).timestamps.dataTimestampDisjoint.begin());
					}
					m_gpuTimestamps.at(i).timestamps.dataTimestampDisjoint.push_back(disjointData);
				}
			}

			if (!m_gpuQueries.at(i).queries.beforeQuery.empty())
			{
				finished = false;
				UINT64 before;
				HRESULT hrBefore = Graphics3D::GetData(m_gpuQueries.at(i).queries.beforeQuery.front().Get(), &before, sizeof(UINT64), 0);
				if (hrBefore == S_OK)
				{
					m_gpuQueries.at(i).queries.beforeQuery.front()->Release();
					m_gpuQueries.at(i).queries.beforeQuery.pop();

					if (m_gpuTimestamps.at(i).timestamps.before.size() == m_framesToRecord)
					{
						m_gpuTimestamps.at(i).timestamps.before.erase(m_gpuTimestamps.at(i).timestamps.before.begin());
					}
					m_gpuTimestamps.at(i).timestamps.before.push_back(before);
				}
			}

			if (!m_gpuQueries.at(i).queries.afterQuery.empty())
			{
				finished = false;
				UINT64 after;
				HRESULT hrAfter = Graphics3D::GetData(m_gpuQueries.at(i).queries.afterQuery.front().Get(), &after, sizeof(UINT64), 0);
				if (hrAfter == S_OK)
				{
					m_gpuQueries.at(i).queries.afterQuery.front()->Release();
					m_gpuQueries.at(i).queries.afterQuery.pop();


					if (m_gpuTimestamps.at(i).timestamps.after.size() == m_framesToRecord)
					{
						m_gpuTimestamps.at(i).timestamps.after.erase(m_gpuTimestamps.at(i).timestamps.after.begin());
					}
					m_gpuTimestamps.at(i).timestamps.after.push_back(after);
				}
			}
		}
	}*/

	return finished;
}

bool GPUProfiler::isRecording() const
{
	return m_profiling;
}

void GPUProfiler::setRecording(bool toSet)
{
	m_profiling = toSet;
}

std::vector<GPUProfiler::GPUTimeData> GPUProfiler::getRecording() const
{
	std::vector<GPUTimeData> data;
	for (size_t i = 0; i < m_gpuTimestamps.size(); i++)
	{
		double low = 0;
		double high = 0;
		std::vector<double> averageVector;

		double avg = 0;
		size_t count = 0;

		for (size_t j = 0; j < m_gpuTimestamps.at(i).measurements.size(); j++)
		{
			double val = m_gpuTimestamps.at(i).measurements[j];
			if (j == 0)
				low = val, high = val;
			else
				low = min(low, val), high = max(high, val);
			avg += val;
			count++;
		}
		avg /= count;

		//for (size_t bar = 0;
		//	bar < m_gpuTimestamps.at(i).timestamps.dataTimestampDisjoint.size() &&
		//	bar < m_gpuTimestamps.at(i).timestamps.before.size() &&
		//	bar < m_gpuTimestamps.at(i).timestamps.after.size(); bar++)
		//{
		//	if (m_gpuTimestamps.at(i).timestamps.dataTimestampDisjoint.at(bar).Frequency != 0) //Stupid failsafe because last frequency is 0? Why?!
		//	{
		//		UINT64 diff = m_gpuTimestamps.at(i).timestamps.after.at(bar) - m_gpuTimestamps.at(i).timestamps.before.at(bar);
		//		double time = double(m_gpuTimestamps.at(i).timestamps.after.at(bar) - m_gpuTimestamps.at(i).timestamps.before.at(bar)) / double(m_gpuTimestamps.at(i).timestamps.dataTimestampDisjoint.at(bar).Frequency);

		//		if (time < low || low == 0)
		//		{
		//			low = time;
		//		}
		//		if (time > high || high == 0)
		//		{
		//			high = time;
		//		}
		//		averageVector.push_back(time);
		//		avg += time;
		//		count++;
		//	}
		//}
		//avg /= count;

		//data.push_back(GPUTimeData(m_gpuTimestamps.at(i).name, high, low, divideAndConquerSummary(averageVector) / averageVector.size()));
		data.push_back(GPUTimeData(m_gpuTimestamps.at(i).name, high, low, avg));
	}
	return data;
}

void GPUProfiler::imgui_profile()
{
	Profiler::start("GPU Profiler");
	m_timeData = getRecording();
	Profiler::stop();
	if (m_timeData.empty())
	{
		if (ImGui::Button("Start GPU profiling"))
		{
			record();
		}
	}
	else
	{
		if (!m_timeData.empty())
		{
			for (size_t i = 0; i < m_timeData.size(); i++)
			{
				ImGui::Text(m_timeData.at(i).name.c_str());
				//Indent
				float indentation = 20.0f;
				ImGui::Indent(indentation);
				ImGui::Text("Low: %lf us", m_timeData.at(i).low * 100000);
				ImGui::Text("High: %lf us", m_timeData.at(i).high * 100000);
				ImGui::Text("Average: %lf us", m_timeData.at(i).average * 100000);
				ImGui::Unindent(indentation);
				ImGui::Spacing();
				ImGui::Separator();
			}
		}
		if (ImGui::Button("Restart"))
		{
			record();
		}
		if (ImGui::Button("Stop profiling"))
		{
			setRecording(false);
		}
	}
}

GPUProfiler::GPUProfiler()
{
	// I said no peeking!
}
