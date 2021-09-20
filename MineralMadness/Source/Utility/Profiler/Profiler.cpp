#include "pch.h"
#include "Profiler.h"
#include "ErrorLogger.h"

#include <d3d11_4.h>
#include <dxgi1_6.h>
#include <psapi.h>
#pragma comment(lib, "dxgi.lib")

Profiler Profiler::m_this;

void Profiler::start(std::string identifier)
{
	m_this.m_queue.push_back(TimeStamp(identifier));
	m_this.m_queue.back().queryTime();
}

void Profiler::stop()
{
	if (m_this.m_queue.size() == 0)
	{
		ErrorLogger::logWarning("(Profiler::stop) Failed recording time: Queue empty!");
		return;
	}
	Recording rec = m_this.m_queue.back().record(m_this.m_frequency);
	m_this.m_queue.pop_back();

	std::vector<std::string> path = m_this.getPathFromQueue();
	m_this.m_collection.add(path, rec);
}

Profiler::Profiler()
{
	QueryPerformanceFrequency(&m_frequency);
	m_vramBuffer = std::shared_ptr<ScrollingBuffer>(new ScrollingBuffer(int(30.0 / TIME_REFRESH)));
	m_ramPageBuffer = std::shared_ptr<ScrollingBuffer>(new ScrollingBuffer(int(30.0 / TIME_REFRESH)));
	m_ramUsageBuffer = std::shared_ptr<ScrollingBuffer>(new ScrollingBuffer(int(30.0 / TIME_REFRESH)));
	m_vramBuffer->AddPoint(0, 0);
	m_ramPageBuffer->AddPoint(0, 0);
	m_ramUsageBuffer->AddPoint(0, 0);
}

void Profiler::imgui_profile()
{
	if (ImGui::Begin("Profiler"))
		m_collection.imgui_profile();

	static float history = 10.0f;
	ImGui::SliderFloat("History", &history, 1, 30, "%.1f s");
	
	static float yLimResult = 0.0f;

	min(m_vramBuffer->Data.size(), history / TIME_REFRESH);

	if (m_refreshTimer == 0.0f)
	{
		float yLim = 0.0f;

		for (int i = 0; i < m_vramBuffer->Data.size(); i++)
		{
			if (m_vramBuffer->Data[i].x > m_time - history)
				yLim = max(yLim, m_vramBuffer->Data[i].y);
		}
		for (int i = 0; i < m_ramPageBuffer->Data.size(); i++)
		{
			if (m_ramPageBuffer->Data[i].x > m_time - history)
				yLim = max(yLim, m_ramPageBuffer->Data[i].y);
		}
		for (int i = 0; i < m_ramUsageBuffer->Data.size(); i++)
		{
			if (m_ramUsageBuffer->Data[i].x > m_time - history)
				yLim = max(yLim, m_ramUsageBuffer->Data[i].y);
		}
		yLimResult = yLim + 50.0f;
	}

	ImPlot::SetNextPlotLimitsX(m_time - history, m_time, ImGuiCond_Always);
	ImPlot::SetNextPlotLimitsY(0, yLimResult, ImGuiCond_Always);


	if (ImPlot::BeginPlot("Memory Usage", "Time", "Usage (MB)", ImVec2(-1, -1))) {
		ImPlot::PlotLine("VRAM", &m_vramBuffer->Data[0].x, &m_vramBuffer->Data[0].y, m_vramBuffer->Data.size(), m_vramBuffer->Offset, 2 * sizeof(float));
		ImPlot::PlotLine("RAM Page", &m_ramPageBuffer->Data[0].x, &m_ramPageBuffer->Data[0].y, m_ramPageBuffer->Data.size(), m_ramPageBuffer->Offset, 2 * sizeof(float));
		ImPlot::PlotLine("RAM usage", &m_ramUsageBuffer->Data[0].x, &m_ramUsageBuffer->Data[0].y, m_ramUsageBuffer->Data.size(), m_ramUsageBuffer->Offset, 2 * sizeof(float));
		ImPlot::EndPlot();
	}

	ImGui::End();
}

std::vector<std::string> Profiler::getPathFromQueue()
{
	std::vector<std::string> path;
	path.resize(m_queue.size());
	std::list<TimeStamp>::iterator it = m_queue.begin();
	for (int i = (int)m_queue.size() - 1; i >= 0; i--)
	{
		path[i] = it->m_identifier;
		it++;
	}
	return path;
}

Profiler* Profiler::getInstance()
{
	return &m_this;
}

void Profiler::update(double dt)
{
	m_time += dt;
	m_refreshTimer += dt;
	m_dt = dt;

	if (m_refreshTimer > TIME_REFRESH)
	{
		m_refreshTimer = 0.0;
		m_collection.refresh();
		updateVramUsage();
		m_vramBuffer->AddPoint((float)m_time, m_vramUsage);
		updateRamUsage();
		m_ramPageBuffer->AddPoint((float)m_time, m_ramPageUsage);
		m_ramUsageBuffer->AddPoint((float)m_time, m_ramUsage);

	}
}

void Profiler::updateRamUsage()
{
	PROCESS_MEMORY_COUNTERS pmc;
	if (K32GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc)))
	{
		m_ramPageUsage = float(pmc.PagefileUsage / 1024.0 / 1024.0);
		m_ramUsage = float(pmc.WorkingSetSize / 1024.0 / 1024.0);
	}
}

void Profiler::updateVramUsage()
{
	IDXGIFactory* dxgifactory = nullptr;
	HRESULT ret_code = ::CreateDXGIFactory(
		__uuidof(IDXGIFactory),
		reinterpret_cast<void**>(&dxgifactory));

	if (SUCCEEDED(ret_code))
	{
		IDXGIAdapter* dxgiAdapter = nullptr;

		if (SUCCEEDED(dxgifactory->EnumAdapters(0, &dxgiAdapter)))
		{
			IDXGIAdapter4* dxgiAdapter4 = NULL;
			if (SUCCEEDED(dxgiAdapter->QueryInterface(__uuidof(IDXGIAdapter4), (void**)&dxgiAdapter4)))
			{
				DXGI_QUERY_VIDEO_MEMORY_INFO info;

				if (SUCCEEDED(dxgiAdapter4->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &info)))
				{
					m_vramUsage = float(info.CurrentUsage / 1024.0 / 1024.0); //MiB
				};

				dxgiAdapter4->Release();
			}
			dxgiAdapter->Release();
		}
		dxgifactory->Release();
	}
}
