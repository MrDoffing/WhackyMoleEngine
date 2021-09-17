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
		m_collection.refresh();
}

void Profiler::getRamUsage()
{
	PROCESS_MEMORY_COUNTERS pmc;
	if (K32GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc)))
	{
		float pageUsage = float(pmc.PagefileUsage / 1024.0 / 1024.0); //MiB
		float workingMemory = float(pmc.WorkingSetSize / 1024.0 / 1024.0); //MiB

		//float quotaPage = float(pmc.QuotaPagedPoolUsage / 1024.0 / 1024.0); //MiB
		//float quotaNonPage = float(pmc.QuotaNonPagedPoolUsage / 1024.0 / 1024.0); //MiB

		//float peakPage = float(pmc.PeakPagefileUsage / 1024.0 / 1024.0); //MiB
		//float cb = float(pmc.cb / 1024.0 / 1024.0); //MiB


		std::cout << "------- Memory ---------\n";
		std::cout << "RAM pagefile: " << pageUsage << "\n";
		std::cout << "RAM working set: " << workingMemory << "\n\n";

		/*cout << "RAM page pool: " << quotaPage << "\n";
		cout << "RAM nonpage pool: " << quotaNonPage << "\n\n";

		cout << "RAM peak page: " << peakPage << "\n";
		cout << "RAM size of structure: " << cb << "\n\n";*/
	}
}

void Profiler::getVramUsage()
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
					float memoryUsage = float(info.CurrentUsage / 1024.0 / 1024.0); //MiB

					std::cout << "VRAM: " << memoryUsage << "\n\n";
				};

				dxgiAdapter4->Release();
			}
			dxgiAdapter->Release();
		}
		dxgifactory->Release();
	}
}
