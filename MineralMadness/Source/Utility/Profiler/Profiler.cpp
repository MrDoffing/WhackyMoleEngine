#include "pch.h"
#include "Profiler.h"
#include "ErrorLogger.h"

//These includes are used to measure GPU usage. Might be improved later.
#include <d3d11_4.h>
#include <dxgi1_6.h>
#include <psapi.h>
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "Source/Utility/Profiler/nvapi64.lib")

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

	//Create buffers for the graphs and initalize them
	m_vramBuffer = std::shared_ptr<ScrollingBuffer>(new ScrollingBuffer(int(30.0 / FAST_TIME_REFRESH)));
	m_ramPageBuffer = std::shared_ptr<ScrollingBuffer>(new ScrollingBuffer(int(30.0 / FAST_TIME_REFRESH)));
	m_ramUsageBuffer = std::shared_ptr<ScrollingBuffer>(new ScrollingBuffer(int(30.0 / FAST_TIME_REFRESH)));
	m_cpuUsageBuffer = std::shared_ptr<ScrollingBuffer>(new ScrollingBuffer(int(30.0 / FAST_TIME_REFRESH)));
	m_gpuUsageBuffer = std::shared_ptr<ScrollingBuffer>(new ScrollingBuffer(int(30.0 / FAST_TIME_REFRESH)));
	m_fpsBuffer = std::shared_ptr<ScrollingBuffer>(new ScrollingBuffer(int(30.0 / FAST_TIME_REFRESH)));
	m_fpsMinBuffer = std::shared_ptr<ScrollingBuffer>(new ScrollingBuffer(int(30.0 / FAST_TIME_REFRESH)));
	m_fpsMaxBuffer = std::shared_ptr<ScrollingBuffer>(new ScrollingBuffer(int(30.0 / FAST_TIME_REFRESH)));
	
	m_vramBuffer->addPoint(0, 0);
	m_ramPageBuffer->addPoint(0, 0);
	m_ramUsageBuffer->addPoint(0, 0);
	m_cpuUsageBuffer->addPoint(0, 0);
	m_gpuUsageBuffer->addPoint(0, 0);
	m_fpsBuffer->addPoint(0, 0);
	m_fpsMinBuffer->addPoint(0, 0);
	m_fpsMaxBuffer->addPoint(0, 0);

	//Borrowed code to measure CPU usage. Will be refined later.
	SYSTEM_INFO sysInfo;
	FILETIME ftime, fsys, fuser;
	GetSystemInfo(&sysInfo);
	m_numProcessors = sysInfo.dwNumberOfProcessors;
	GetSystemTimeAsFileTime(&ftime);
	memcpy(&m_lastCPU, &ftime, sizeof(FILETIME));
	m_currentProcess = GetCurrentProcess();
	GetProcessTimes(m_currentProcess, &ftime, &ftime, &fsys, &fuser);
	memcpy(&m_lastSysCPU, &fsys, sizeof(FILETIME));
	memcpy(&m_lastUserCPU, &fuser, sizeof(FILETIME));
}

void Profiler::imgui_profile()
{
	//One window for timings
	if (ImGui::Begin("Profiler timings"))
	{
		std::string fps = "FPS: " + std::to_string(m_fpsSlow);
		ImGui::BulletText(fps.c_str());
		m_collection.imgui_profile();
	}

	ImGui::End();

	//Another window for graphs
	if (ImGui::Begin("Profiler graphs"))
	{
		static float shownTime = 10.0f;
		ImGui::SliderFloat("Shown Time", &shownTime, 1, 30, "%.1f s");

		plotFps(shownTime);
		plotCpuAndGpu(shownTime);
		plotMemory(shownTime);
	}
	ImGui::End();
}

void Profiler::plotMemory(float timeShown)
{
	//Figure out plot limits
	static float yLimResult = 0.0f;
	double timeLimit = max(m_time - timeShown, 0.2);

	if (m_fastRefreshTimer == 0.0)
	{
		float yLim = 0.0f;

		for (int i = 0; i < m_vramBuffer->m_data.size(); i++)
		{
			if (m_vramBuffer->m_data[i].x > timeLimit)
				yLim = max(yLim, m_vramBuffer->m_data[i].y);
		}
		for (int i = 0; i < m_ramPageBuffer->m_data.size(); i++)
		{
			if (m_ramPageBuffer->m_data[i].x > timeLimit)
				yLim = max(yLim, m_ramPageBuffer->m_data[i].y);
		}
		for (int i = 0; i < m_ramUsageBuffer->m_data.size(); i++)
		{
			if (m_ramUsageBuffer->m_data[i].x > timeLimit)
				yLim = max(yLim, m_ramUsageBuffer->m_data[i].y);
		}
		yLimResult = yLim + 50.0f;
	}

	ImPlot::SetNextPlotLimitsX(m_time - timeShown, m_time, ImGuiCond_Always);
	ImPlot::SetNextPlotLimitsY(0, yLimResult, ImGuiCond_Always);

	//Draw plot
	if (ImPlot::BeginPlot("Memory Usage", "Time (s)", "Usage (MB)", ImVec2(-1, 200)))
	{
		ImPlot::PlotLine("VRAM", &m_vramBuffer->m_data[0].x, &m_vramBuffer->m_data[0].y, m_vramBuffer->m_data.size(), m_vramBuffer->m_offset, 2 * sizeof(float));
		ImPlot::PlotLine("RAM page", &m_ramPageBuffer->m_data[0].x, &m_ramPageBuffer->m_data[0].y, m_ramPageBuffer->m_data.size(), m_ramPageBuffer->m_offset, 2 * sizeof(float));
		ImPlot::PlotLine("RAM physical", &m_ramUsageBuffer->m_data[0].x, &m_ramUsageBuffer->m_data[0].y, m_ramUsageBuffer->m_data.size(), m_ramUsageBuffer->m_offset, 2 * sizeof(float));
		ImPlot::EndPlot();
	}
}

void Profiler::plotCpuAndGpu(float timeShown)
{
	ImPlot::SetNextPlotLimitsX(m_time - timeShown, m_time, ImGuiCond_Always);
	ImPlot::SetNextPlotLimitsY(0, 101, ImGuiCond_Always);

	if (ImPlot::BeginPlot("CPU and GPU Usage", "Time (s)", "Usage (%)", ImVec2(-1, 200)))
	{
		ImPlot::PlotLine("CPU", &m_cpuUsageBuffer->m_data[0].x, &m_cpuUsageBuffer->m_data[0].y, m_cpuUsageBuffer->m_data.size(), m_cpuUsageBuffer->m_offset, 2 * sizeof(float));
		ImPlot::PlotLine("GPU", &m_gpuUsageBuffer->m_data[0].x, &m_gpuUsageBuffer->m_data[0].y, m_gpuUsageBuffer->m_data.size(), m_gpuUsageBuffer->m_offset, 2 * sizeof(float));
		ImPlot::EndPlot();
	}
}

void Profiler::plotFps(float timeShown)
{
	//Figure out plot limits
	static float yLimMax = 0.0f;
	static float yLimMin = 0.0f;
	double timeLimit = max(m_time - timeShown, 0.2);

	if (m_fastRefreshTimer == 0.0)
	{
		float yMax = 0.0f;
		float yMin = 100000.0f;

		for (int i = 0; i < m_fpsMinBuffer->m_data.size(); i++)
		{
			if (m_fpsMinBuffer->m_data[i].x > timeLimit)
				yMin = min(yMin, m_fpsMinBuffer->m_data[i].y);
		}
		for (int i = 0; i < m_fpsMaxBuffer->m_data.size(); i++)
		{
			if (m_fpsMaxBuffer->m_data[i].x > timeLimit)
				yMax = max(yMax, m_fpsMaxBuffer->m_data[i].y);
		}
		yLimMax = yMax * 1.1f;
		yLimMin = yMin * 0.9f;
	}

	ImPlot::SetNextPlotLimitsX(m_time - timeShown, m_time, ImGuiCond_Always);
	ImPlot::SetNextPlotLimitsY(yLimMin, yLimMax, ImGuiCond_Always);

	//Draw plot
	if (ImPlot::BeginPlot("Framerate", "Time (s)", "FPS", ImVec2(-1, 200)))
	{
		ImPlot::SetNextLineStyle(ImVec4(0.2f, 0.7f, 1.0f, 1.0f), 1.5f);
		ImPlot::PlotLine("Average FPS", &m_fpsBuffer->m_data[0].x, &m_fpsBuffer->m_data[0].y, m_fpsBuffer->m_data.size(), m_fpsBuffer->m_offset, 2 * sizeof(float));
		ImPlot::SetNextFillStyle(ImVec4(0.1f, 0.4f, 1.0f, 1.0f), 0.25f);
		ImPlot::PlotShaded("Min/Max FPS", &m_fpsMinBuffer->m_data[0].x, &m_fpsMinBuffer->m_data[0].y, &m_fpsMaxBuffer->m_data[0].y, m_fpsMaxBuffer->m_data.size(), m_fpsMaxBuffer->m_offset, 2 * sizeof(float));
		ImPlot::EndPlot();
	}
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
	m_fastRefreshTimer += dt;
	m_dt = dt;
	m_numberOfFrames++;
	m_fastNumberOfFrames++;

	m_dtMin = min(m_dtMin, dt);
	m_dtMax = max(m_dtMax, dt);

	if (m_refreshTimer > TIME_REFRESH)
	{
		m_collection.refresh();
		m_fpsSlow = m_numberOfFrames / m_refreshTimer;

		m_refreshTimer = 0.0;
		m_numberOfFrames = 0;
	}
	if (m_fastRefreshTimer > FAST_TIME_REFRESH)
	{
		//Save framerate measurements
		m_fps = m_fastNumberOfFrames / m_fastRefreshTimer;
		m_fpsBuffer->addPoint((float)m_time, (float)m_fps);
		m_fpsMinBuffer->addPoint((float)m_time, float(1.0 / m_dtMax));
		m_fpsMaxBuffer->addPoint((float)m_time, float(1.0 / m_dtMin));

		//Update and save usage metrics
		updateVramUsage();
		m_vramBuffer->addPoint((float)m_time, m_vramUsage);
		updateRamUsage();
		m_ramPageBuffer->addPoint((float)m_time, m_ramPageUsage);
		m_ramUsageBuffer->addPoint((float)m_time, m_ramUsage);
		updateCpuUsage();
		m_cpuUsageBuffer->addPoint((float)m_time, m_cpuUsage);
		updateGpuUsage();
		m_gpuUsageBuffer->addPoint((float)m_time, m_gpuUsage);

		m_dtMin = 100000.0;
		m_dtMax = 0.0;
		m_fastNumberOfFrames = 0;
		m_fastRefreshTimer = 0.0;
	}
}

void Profiler::updateRamUsage()
{
	PROCESS_MEMORY_COUNTERS pmc;
	if (K32GetProcessMemoryInfo(m_currentProcess, &pmc, sizeof(pmc)))
	{
		m_ramPageUsage = float(pmc.PagefileUsage / 1024.0 / 1024.0);
		m_ramUsage = float(pmc.WorkingSetSize / 1024.0 / 1024.0);
	}
}

//From Canvas example. Might be possible to simplify and optimize.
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
					m_vramUsage = float(info.CurrentUsage / 1024.0 / 1024.0);
				};

				dxgiAdapter4->Release();
			}
			dxgiAdapter->Release();
		}
		dxgifactory->Release();
	}
}

//The code below is "borrowed" and somewhat questionable, but it might work
void Profiler::updateCpuUsage()
{
	FILETIME ftime, fsys, fuser;
	ULARGE_INTEGER now, sys, user;
	double percent;

	GetSystemTimeAsFileTime(&ftime);
	memcpy(&now, &ftime, sizeof(FILETIME));

	GetProcessTimes(m_currentProcess, &ftime, &ftime, &fsys, &fuser);
	memcpy(&sys, &fsys, sizeof(FILETIME));
	memcpy(&user, &fuser, sizeof(FILETIME));
	percent = double((sys.QuadPart - m_lastSysCPU.QuadPart) + (user.QuadPart - m_lastUserCPU.QuadPart));
	percent /= (now.QuadPart - m_lastCPU.QuadPart);
	percent /= m_numProcessors;
	m_lastCPU = now;
	m_lastUserCPU = user;
	m_lastSysCPU = sys;

	//std::cout << "CPU usage: " << percent * 100 << "\n";
	m_cpuUsage = (float)percent * 100.0f;
}

// magic numbers, do not change them
#define NVAPI_MAX_PHYSICAL_GPUS   64
#define NVAPI_MAX_USAGES_PER_GPU  34

// function pointer types
typedef int* (*NvAPI_QueryInterface_t)(unsigned int offset);
typedef int (*NvAPI_Initialize_t)();
typedef int (*NvAPI_EnumPhysicalGPUs_t)(int** handles, int* count);
typedef int (*NvAPI_GPU_GetUsages_t)(int* handle, unsigned int* usages);

//The code below is "borrowed" and somewhat questionable, but it might work
void Profiler::updateGpuUsage()
{
	HMODULE hmod = LoadLibraryA("nvapi64.dll");
	if (hmod == NULL)
	{
		//std::cout << "Couldn't find nvapi.dll" << std::endl;
		//If you're not using an Nvidia GPU I don't know what to do for now
		return;
	}

	// nvapi.dll internal function pointers
	NvAPI_QueryInterface_t      NvAPI_QueryInterface = NULL;
	NvAPI_Initialize_t          NvAPI_Initialize = NULL;
	NvAPI_EnumPhysicalGPUs_t    NvAPI_EnumPhysicalGPUs = NULL;
	NvAPI_GPU_GetUsages_t       NvAPI_GPU_GetUsages = NULL;

	// nvapi_QueryInterface is a function used to retrieve other internal functions in nvapi.dll
	NvAPI_QueryInterface = (NvAPI_QueryInterface_t)GetProcAddress(hmod, "nvapi_QueryInterface");

	// some useful internal functions that aren't exported by nvapi.dll
	NvAPI_Initialize = (NvAPI_Initialize_t)(*NvAPI_QueryInterface)(0x0150E828);
	NvAPI_EnumPhysicalGPUs = (NvAPI_EnumPhysicalGPUs_t)(*NvAPI_QueryInterface)(0xE5AC921F);
	NvAPI_GPU_GetUsages = (NvAPI_GPU_GetUsages_t)(*NvAPI_QueryInterface)(0x189A1FDF);

	if (NvAPI_Initialize == NULL || NvAPI_EnumPhysicalGPUs == NULL ||
		NvAPI_EnumPhysicalGPUs == NULL || NvAPI_GPU_GetUsages == NULL)
	{
		std::cout << "Couldn't get functions in nvapi.dll" << std::endl;
		return;
	}

	// initialize NvAPI library, call it once before calling any other NvAPI functions
	(*NvAPI_Initialize)();

	int          gpuCount = 0;
	int* gpuHandles[NVAPI_MAX_PHYSICAL_GPUS] = { NULL };
	unsigned int gpuUsages[NVAPI_MAX_USAGES_PER_GPU] = { 0 };

	// gpuUsages[0] must be this value, otherwise NvAPI_GPU_GetUsages won't work
	gpuUsages[0] = (NVAPI_MAX_USAGES_PER_GPU * 4) | 0x10000;

	(*NvAPI_EnumPhysicalGPUs)(gpuHandles, &gpuCount);

	// print GPU usage every second
	(*NvAPI_GPU_GetUsages)(gpuHandles[0], gpuUsages);
	int usage = gpuUsages[3];
	//std::cout << "GPU Usage: " << usage << std::endl;
	m_gpuUsage = (float)usage;
}


