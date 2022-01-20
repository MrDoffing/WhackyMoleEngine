#include "pch.h"
#include "GPUProfiler.h"
#include "Graphics.h"
#include "Profiler.h"

GPUProfiler GPUProfiler::m_this;

GPUProfiler* GPUProfiler::getInstance()
{
	return &m_this;
}

void GPUProfiler::record()
{
	m_profiling = true;

	m_gpuQueries.clear();
}

void GPUProfiler::start(std::string name)
{
	if (!m_this.m_profiling) // return if not profiling
		return;

	// find query
	int idx = -1;
	for (size_t i = 0; i < m_this.m_gpuQueries.size(); i++)
		if (m_this.m_gpuQueries.at(i).getIdentifier() == name)
			idx = (int)i;
	if (idx == -1)
	{
		// didnt find
		m_this.m_gpuQueries.push_back(GPUMeasurement(name));
		idx = (int)m_this.m_gpuQueries.size() - 1;
	}

	// begin measure
	m_this.m_gpuQueries[idx].begin();
}

void GPUProfiler::stop(std::string name)
{
	for (size_t i = 0; i < m_this.m_gpuQueries.size(); i++)
	{
		if (m_this.m_gpuQueries.at(i).getIdentifier() == name)
		{
			m_this.m_gpuQueries[i].end();
			break;
		}
	}
}
void GPUProfiler::update(double dt)
{
	if (m_profiling)
	{
		for (size_t i = 0; i < m_gpuQueries.size(); i++)
			m_gpuQueries[i].update(dt);

		m_timer += dt;
		if (m_timer >= m_cycleReset)
		{
			m_timer -= m_cycleReset;
			// fetch metrics
			m_metrics.clear();
			m_metrics.resize(m_gpuQueries.size());
			for (size_t i = 0; i < m_gpuQueries.size(); i++)
			{
				m_metrics[i].identifier = m_gpuQueries[i].getIdentifier();
				m_metrics[i].averageMeasurement = m_gpuQueries[i].getAverageMeasurement();
				m_metrics[i].highMeasurement = m_gpuQueries[i].getHighMeasurement();
				m_metrics[i].lowMeasurement = m_gpuQueries[i].getLowMeasurement();
				m_metrics[i].frameCount = m_gpuQueries[i].getFrameCount();
				m_gpuQueries[i].flushPreviousMeasurements();
			}
		}
	}
}

bool GPUProfiler::isRecording() const
{
	return m_profiling;
}

void GPUProfiler::setRecording(bool toSet)
{
	m_profiling = toSet;
}

void GPUProfiler::imgui_profile()
{
	if (!m_profiling)
	{
		if (ImGui::Button("Start GPU profiling"))
			record();
	}
	else
	{
		for (size_t i = 0; i < m_metrics.size(); i++)
		{
			float indentation = 20.0f;

			std::string nodeStr = "";
			nodeStr += m_metrics[i].identifier + " : ";
			nodeStr += std::to_string(m_metrics[i].averageMeasurement * 1000) + " ms";

			if (ImGui::TreeNodeEx(std::to_string(i).c_str(), ImGuiTreeNodeFlags_None, nodeStr.c_str())) {
				ImGui::Indent(indentation);
				ImGui::Text("High: %f ms", m_metrics[i].highMeasurement * 1000);
				ImGui::Text("Low: %f ms", m_metrics[i].lowMeasurement * 1000);
				ImGui::Text("Frames: %i", m_metrics[i].frameCount);
				ImGui::Unindent(indentation);
				ImGui::TreePop();
			}
		}
		if (ImGui::Button("Stop profiling"))
			setRecording(false);
	}
}

GPUProfiler::GPUProfiler()
{
	// I said no peeking!
	// Natnat was here
}
