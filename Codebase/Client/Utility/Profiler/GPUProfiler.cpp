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
			while (!m_gpuQueries.at(i).queries.empty() && m_gpuQueries.at(i).queries.front().ready)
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
				else
					break; // stop checking queries
			}
		}
	}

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
				ImGui::Text("Low: %lf ms", m_timeData.at(i).low * 1000);
				ImGui::Text("High: %lf ms", m_timeData.at(i).high * 1000);
				ImGui::Text("Average: %lf ms", m_timeData.at(i).average * 1000);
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
