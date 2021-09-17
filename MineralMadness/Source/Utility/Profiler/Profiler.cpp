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
}

void Profiler::imgui_profile() 
{
	if (ImGui::Begin("Profiler"))
		m_collection.imgui_profile();

	static float xs[1001], ys[1001], ys1[1001], ys2[1001], ys3[1001], ys4[1001];
	srand(0);
	for (int i = 0; i < 1001; ++i) {
		xs[i] = i * 0.001f;
		ys[i] = 0.25f + 0.25f * sinf(25 * xs[i]) * sinf(5 * xs[i]);
		ys1[i] = ys[i];
		ys2[i] = ys[i];
		ys3[i] = 0.75f + 0.2f * sinf(25 * xs[i]);
		ys4[i] = 0.75f + 0.1f * cosf(25 * xs[i]);
	}
	static float alpha = 0.25f;
	ImGui::DragFloat("Alpha", &alpha, 0.01f, 0, 1);

	if (ImPlot::BeginPlot("Shaded Plots", "X-Axis", "Y-Axis")) {
		ImPlot::PushStyleVar(ImPlotStyleVar_FillAlpha, alpha);
		ImPlot::PlotShaded("Uncertain Data", xs, ys1, ys2, 1001);
		ImPlot::PlotLine("Uncertain Data", xs, ys, 1001);
		ImPlot::PlotShaded("Overlapping", xs, ys3, ys4, 1001);
		ImPlot::PlotLine("Overlapping", xs, ys3, 1001);
		ImPlot::PlotLine("Overlapping", xs, ys4, 1001);
		ImPlot::PopStyleVar();
		ImPlot::EndPlot();
	}
	
	ImGui::End();
}

std::vector<std::string> Profiler::getPathFromQueue() 
{
	std::vector<std::string> path;
	path.resize(m_queue.size());
	std::list<TimeStamp>::iterator it = m_queue.begin();
	for (int i = (int)m_queue.size()-1; i >= 0; i--) 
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
	size_t iter = (size_t)(m_time / TIME_REFRESH);
	m_time -= TIME_REFRESH * iter;
	if (iter)
	{
		m_collection.refresh();
		updateVramUsage();
		updateRamUsage();
	}
}

void Profiler::updateRamUsage()
{
	PROCESS_MEMORY_COUNTERS pmc;
	if (K32GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc)))
	{
		m_pageUsage = float(pmc.PagefileUsage / 1024.0 / 1024.0); //MiB
		m_workingRamUsage = float(pmc.WorkingSetSize / 1024.0 / 1024.0); //MiB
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
