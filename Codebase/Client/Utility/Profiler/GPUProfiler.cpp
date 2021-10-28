#include "pch.h"
#include "GPUProfiler.h"
#include "Graphics.h"
#include "Profiler.h"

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

void GPUProfiler::start(std::string name)
{
	ID3D11DeviceContext* dc = Graphics::getDeviceContext();
	if (m_this.m_profiling) //Are we profiling
	{
		bool found = false;
		for (size_t i = 0; i < m_this.m_gpuQueries.size(); i++)
		{
			if (m_this.m_gpuQueries.at(i).name == name)
			{
				found = true;
				if (m_this.m_gpuQueries.at(i).recording) //Is this functioned being recorded?
				{
					if (m_this.m_gpuQueries.at(i).queries.disjointQuery.size() == m_this.m_framesToRecord)
						m_this.m_gpuQueries.at(i).queries.disjointQuery.pop();
					Microsoft::WRL::ComPtr<ID3D11Query> newDisjointQuery;
					m_this.createTimestampQuery(newDisjointQuery.GetAddressOf(), D3D11_QUERY::D3D11_QUERY_TIMESTAMP_DISJOINT);
					m_this.m_gpuQueries.at(i).queries.disjointQuery.push(newDisjointQuery);

					if (m_this.m_gpuQueries.at(i).queries.beforeQuery.size() == m_this.m_framesToRecord)
						m_this.m_gpuQueries.at(i).queries.beforeQuery.pop();
					Microsoft::WRL::ComPtr<ID3D11Query> newBeforeQuery;
					m_this.createTimestampQuery(newBeforeQuery.GetAddressOf(), D3D11_QUERY::D3D11_QUERY_TIMESTAMP);
					m_this.m_gpuQueries.at(i).queries.beforeQuery.push(newBeforeQuery);

					if (m_this.m_gpuQueries.at(i).queries.afterQuery.size() == m_this.m_framesToRecord)
						m_this.m_gpuQueries.at(i).queries.afterQuery.pop();
					Microsoft::WRL::ComPtr<ID3D11Query> newAfterQuery;
					m_this.createTimestampQuery(newAfterQuery.GetAddressOf(), D3D11_QUERY::D3D11_QUERY_TIMESTAMP);
					m_this.m_gpuQueries.at(i).queries.afterQuery.push(newAfterQuery);

					dc->Begin(m_this.m_gpuQueries.at(i).queries.disjointQuery.back().Get());
					dc->End(m_this.m_gpuQueries.at(i).queries.beforeQuery.back().Get());

					break;
				}
			}
		}
		if (!found)
		{
			m_this.m_gpuQueries.push_back(GPUQueryQueue(name));

			Microsoft::WRL::ComPtr<ID3D11Query> newDisjointQuery;
			m_this.createTimestampQuery(newDisjointQuery.GetAddressOf(), D3D11_QUERY::D3D11_QUERY_TIMESTAMP_DISJOINT);
			m_this.m_gpuQueries.back().queries.disjointQuery.push(newDisjointQuery);

			Microsoft::WRL::ComPtr<ID3D11Query> newBeforeQuery;
			m_this.createTimestampQuery(newBeforeQuery.GetAddressOf(), D3D11_QUERY::D3D11_QUERY_TIMESTAMP);
			m_this.m_gpuQueries.back().queries.beforeQuery.push(newBeforeQuery);

			Microsoft::WRL::ComPtr<ID3D11Query> newAfterQuery;
			m_this.createTimestampQuery(newAfterQuery.GetAddressOf(), D3D11_QUERY::D3D11_QUERY_TIMESTAMP);
			m_this.m_gpuQueries.back().queries.afterQuery.push(newAfterQuery);

			dc->Begin(m_this.m_gpuQueries.back().queries.disjointQuery.back().Get());
			dc->End(m_this.m_gpuQueries.back().queries.beforeQuery.back().Get());

			m_this.m_gpuTimestamps.push_back(GPUTimestamps(name));
		}
	}
}

void GPUProfiler::stop(std::string name)
{
	ID3D11DeviceContext* dc = Graphics::getDeviceContext();
	for (size_t i = 0; i < m_this.m_gpuQueries.size(); i++)
	{
		if (m_this.m_gpuQueries.at(i).name == name)
		{
			if (!m_this.m_gpuQueries.at(i).queries.afterQuery.empty() && !m_this.m_gpuQueries.at(i).queries.disjointQuery.empty())
			{
				dc->End(m_this.m_gpuQueries.at(i).queries.afterQuery.back().Get());
				dc->End(m_this.m_gpuQueries.at(i).queries.disjointQuery.back().Get());
				m_this.m_gpuQueries.at(i).framesQueried++;

				break;
			}
		}
	}
}
bool GPUProfiler::update()
{
	bool finished = true;
	ID3D11DeviceContext* dc = Graphics::getDeviceContext();
	if (m_profiling && !m_gpuQueries.empty())
	{
		for (size_t i = 0; i < m_gpuQueries.size(); i++)
		{

			if (!m_gpuQueries.at(i).queries.disjointQuery.empty())
			{
				finished = false;
				D3D11_QUERY_DATA_TIMESTAMP_DISJOINT disjointData;
				HRESULT hrDisjoint = dc->GetData(m_gpuQueries.at(i).queries.disjointQuery.front().Get(), &disjointData, sizeof(D3D11_QUERY_DATA_TIMESTAMP_DISJOINT), 0);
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
				HRESULT hrBefore = dc->GetData(m_gpuQueries.at(i).queries.beforeQuery.front().Get(), &before, sizeof(UINT64), 0);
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
				HRESULT hrAfter = dc->GetData(m_gpuQueries.at(i).queries.afterQuery.front().Get(), &after, sizeof(UINT64), 0);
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

vector<GPUProfiler::GPUTimeData> GPUProfiler::getRecording() const
{
	vector<GPUTimeData> data;
	for (size_t i = 0; i < m_gpuTimestamps.size(); i++)
	{
		double low = 0;
		double high = 0;
		std::vector<double> averageVector;

		for (size_t bar = 0;
			bar < m_gpuTimestamps.at(i).timestamps.dataTimestampDisjoint.size() &&
			bar < m_gpuTimestamps.at(i).timestamps.before.size() &&
			bar < m_gpuTimestamps.at(i).timestamps.after.size(); bar++)
		{
			if (m_gpuTimestamps.at(i).timestamps.dataTimestampDisjoint.at(bar).Frequency != 0) //Stupid failsafe because last frequency is 0? Why?!
			{
				double time = double(m_gpuTimestamps.at(i).timestamps.after.at(bar) - m_gpuTimestamps.at(i).timestamps.before.at(bar)) / double(m_gpuTimestamps.at(i).timestamps.dataTimestampDisjoint.at(bar).Frequency);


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
		}
		data.push_back(GPUTimeData(m_gpuTimestamps.at(i).name, high, low, divideAndConquerSummary(averageVector) / averageVector.size()));
	}
	return data;
}

float GPUProfiler::getRecordPercentage() const
{
	int maxFrames = 0;
	int recordedFrames = 0;
	for (size_t i = 0; i < m_gpuQueries.size(); i++)
	{
		maxFrames += m_framesToRecord;
		recordedFrames += m_gpuQueries.at(i).framesQueried;
	}
	return float((float)recordedFrames / (float)maxFrames) * 100.f;
}

void GPUProfiler::imgui_profile()
{
	if (ImGui::Begin("GPU profiling", NULL, ImGuiWindowFlags_AlwaysAutoResize))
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
		ImGui::End();
	}
}

GPUProfiler::GPUProfiler() {

}
