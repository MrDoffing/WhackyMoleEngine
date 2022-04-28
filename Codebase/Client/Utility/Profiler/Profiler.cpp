#include "pch.h"
#include "Profiler.h"
#include "ErrorLogger.h"
#include "IOHandler.h"

Profiler Profiler::m_this;

void Profiler::start(std::string identifier)
{
	m_this.checkBenchmarkStart(identifier);
#if DEV_MODE
	m_this.m_mtx.lock();
	m_this.m_queue.push_back(TimeStamp(identifier));
	m_this.m_queue.back().queryTime();
	m_this.m_mtx.unlock();
#endif
}

LONGLONG Profiler::stop()
{
	LONGLONG returnTime = 0;
#if DEV_MODE
	m_this.m_mtx.lock();
	Recording rec("", 0);

	if (m_this.m_queue.size() == 0)
	{
		ErrorLogger::logWarning("(Profiler::stop) Failed recording time: Queue empty!");
	}
	else
	{
		rec = m_this.m_queue.back().record(m_this.m_frequency);
		m_this.m_queue.pop_back();
		std::vector<std::string> path = m_this.getPathFromQueue();
		m_this.m_collection.add(path, rec);
		returnTime = rec.getElapsedMilliseconds();
	}

	m_this.m_mtx.unlock();
#endif
	return returnTime;
}

void Profiler::flush()
{
	m_this.m_collection.clear();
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

	//Get initial values for CPU usage measurements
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

	//Create IDXGI adapter for VRAM measurements
	std::shared_ptr<IDXGIFactory> dxgifactory;
	std::shared_ptr<IDXGIAdapter> dxgiAdapter;
	if (SUCCEEDED(CreateDXGIFactory(__uuidof(IDXGIFactory),
		reinterpret_cast<void**>(&dxgifactory))))
	{
		if (SUCCEEDED(dxgifactory->EnumAdapters(0, reinterpret_cast<IDXGIAdapter**>(&dxgiAdapter))))
		{
			if (FAILED(dxgiAdapter->QueryInterface(__uuidof(IDXGIAdapter4), (void**)&m_idxgiAdapter)))
			{
				ErrorLogger::logError("Failed to create adapter for VRAM logging");
			}
		}
	}
}

void Profiler::plotMemory(float timeShown)
{
	//Figure out plot limits
	static float yLimResult = 0.0f;
	double timeLimit = m_time - timeShown;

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
		yLimResult = yLim * 1.1f;
	}

	ImPlot::SetNextPlotLimitsX(timeLimit, m_time, ImGuiCond_Always);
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
	double timeLimit = m_time - timeShown;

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

	ImPlot::SetNextPlotLimitsX(timeLimit, m_time, ImGuiCond_Always);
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

		//Reset variables
		m_dtMin = 1000.0;
		m_dtMax = 0.0001;
		m_fastNumberOfFrames = 0;
		m_fastRefreshTimer = 0.0;
	}
}

void Profiler::imgui_timings()
{
	std::string fps = "FPS: " + std::to_string(m_fpsSlow);
	ImGui::BulletText(fps.c_str());
	if (ImGui::Button("Clear"))
		flush();
	m_collection.imgui_profile();
}

void Profiler::imgui_graphs()
{
	static float shownTime = 10.0f;
	ImGui::SliderFloat("Shown Time", &shownTime, 1, 30, "%.1f s");

	plotFps(shownTime);
	plotCpuAndGpu(shownTime);
	plotMemory(shownTime);
}

void Profiler::startBenchmark()
{
	m_benchmarkStart = m_time;
	QueryPerformanceCounter(&m_benchmarkGameLoop);
	QueryPerformanceCounter(&m_benchmarkUpdate);
	QueryPerformanceCounter(&m_benchmarkDraw);
}

void Profiler::stopBenchmark()
{
	//Sort the result vectors so we can extract percentiles
	sort(m_gameLoopTimes.begin(), m_gameLoopTimes.end());
	sort(m_updateTimes.begin(), m_updateTimes.end());
	sort(m_drawTimes.begin(), m_drawTimes.end());

	for (int i = 0; i < m_gameLoopTimes.size(); i++)
	{
		//Save average and 99th percentile data in the x and y components
		m_benchmarkResults[0].x += m_gameLoopTimes[i];
		if (i > m_gameLoopTimes.size() * 0.99)
			m_benchmarkResults[0].y += m_gameLoopTimes[i];
	}
	//Calculate averages
	m_benchmarkResults[0].x /= m_gameLoopTimes.size();
	m_benchmarkResults[0].y /= m_gameLoopTimes.size() * 0.01f;

	for (int i = 0; i < m_updateTimes.size(); i++)
	{
		//Save average and 99th percentile data in the x and y components
		m_benchmarkResults[1].x += m_updateTimes[i];
		if (i > m_updateTimes.size() * 0.99)
			m_benchmarkResults[1].y += m_updateTimes[i];
	}
	//Calculate averages
	m_benchmarkResults[1].x /= m_updateTimes.size();
	m_benchmarkResults[1].y /= m_updateTimes.size() * 0.01f;

	for (int i = 0; i < m_drawTimes.size(); i++)
	{
		//Save average and 99th percentile data in the x and y components
		m_benchmarkResults[2].x += m_drawTimes[i];
		if (i > m_drawTimes.size() * 0.99)
			m_benchmarkResults[2].y += m_drawTimes[i];
	}
	//Calculate averages
	m_benchmarkResults[2].x /= m_updateTimes.size();
	m_benchmarkResults[2].y /= m_updateTimes.size() * 0.01f;

	std::cout << "\t\tAverage\t\tLow\n";
	std::cout << "Game Loop\t" << int(10000 / m_benchmarkResults[0].x) * 0.1 << "\t\t" << int(10000 / m_benchmarkResults[0].y) * 0.1 << "\n";
	std::cout << "Update\t\t" << int(10000 / m_benchmarkResults[1].x) * 0.1 << "\t\t" << int(10000 / m_benchmarkResults[1].y) * 0.1 << "\n";
	std::cout << "Draw\t\t" << int(10000 / m_benchmarkResults[2].x) * 0.1 << "\t\t" << int(10000 / m_benchmarkResults[2].y) * 0.1 << "\n";

	//Clear all benchmark variables
	m_benchmarkStart = 0.0;
	m_gameLoopTimes.clear();
	m_updateTimes.clear();
	m_drawTimes.clear();
}

float2* Profiler::getBenchmarkResults()
{
	return m_benchmarkResults;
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

void Profiler::updateVramUsage()
{
	DXGI_QUERY_VIDEO_MEMORY_INFO info;
	if (SUCCEEDED(m_idxgiAdapter->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &info)))
	{
		m_vramUsage = float(info.CurrentUsage / 1024.0 / 1024.0);
	}
}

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

	m_cpuUsage = float(percent * 100.0);
}

//The code below is heavily inspired by: http://eliang.blogspot.com/2011/05/getting-nvidia-gpu-usage-in-c.html.
void Profiler::updateGpuUsage()
{
	//Function pointer types
	typedef int* (*NvAPI_QueryInterface_t)(unsigned int offset);
	typedef int (*NvAPI_Initialize_t)();
	typedef int (*NvAPI_EnumPhysicalGPUs_t)(int** handles, int* count);
	typedef int (*NvAPI_GPU_GetUsages_t)(int* handle, unsigned int* usages);

	HMODULE hmod = LoadLibraryA("nvapi64.dll");
	if (hmod == NULL)
	{
		//If you're not using an Nvidia GPU I don't know what to do
		return;
	}

	//NvAPI internal function pointers
	NvAPI_QueryInterface_t NvAPI_QueryInterface = NULL;
	NvAPI_Initialize_t NvAPI_Initialize = NULL;
	NvAPI_EnumPhysicalGPUs_t NvAPI_EnumPhysicalGPUs = NULL;
	NvAPI_GPU_GetUsages_t NvAPI_GPU_GetUsages = NULL;

	//Get address to access internal functions
	NvAPI_QueryInterface = (NvAPI_QueryInterface_t)GetProcAddress(hmod, "nvapi_QueryInterface");

	//Magical internal NvAPI functions
	NvAPI_Initialize = (NvAPI_Initialize_t)(*NvAPI_QueryInterface)(0x0150E828);
	NvAPI_EnumPhysicalGPUs = (NvAPI_EnumPhysicalGPUs_t)(*NvAPI_QueryInterface)(0xE5AC921F);
	NvAPI_GPU_GetUsages = (NvAPI_GPU_GetUsages_t)(*NvAPI_QueryInterface)(0x189A1FDF);

	//Return if any of the functions above failed
	if (NvAPI_Initialize == NULL || NvAPI_EnumPhysicalGPUs == NULL || NvAPI_GPU_GetUsages == NULL)
	{
		ErrorLogger::logWarning("Couldn't get functions in nvapi.dll");
		return;
	}

	(*NvAPI_Initialize)();	//Initialize NvAPI library

	int gpuCount = 0;
	int* gpuHandles[1] = { NULL };		//1 GPU
	unsigned int gpuUsages[34] = { 0 };	//34 different usages
	gpuUsages[0] = (34 * 4) | 0x10000;	//Set some magic value

	//Get GPU usage
	(*NvAPI_EnumPhysicalGPUs)(gpuHandles, &gpuCount);
	(*NvAPI_GPU_GetUsages)(gpuHandles[0], gpuUsages);
	m_gpuUsage = (float)gpuUsages[3];
}

void Profiler::saveBenchmark()
{
	//Get a time string to name file
	time_t currentTime;
	std::unique_ptr<tm> timeStruct(new tm);
	char timeString[100];
	time(&currentTime);
	localtime_s(timeStruct.get(), &currentTime);
	strftime(timeString, 50, "%H%M%S", timeStruct.get());

	//Open file
	std::ofstream file;
	std::string fileName = "../Benchmarks/BM_";
	fileName.append(timeString);
	fileName.append(".csv");
	file.open(fileName);

	//Separator for csv file
	const char separator = ',';

	if (file.is_open())
	{
		//Names and units on the first line
		file << "Index" <<
			separator << "Time (s)" <<
			separator << "FPS (average)" <<
			separator << "FPS (min)" <<
			separator << "FPS (max)" <<
			separator << "CPU usage (%)" <<
			separator << "GPU usage (%)" <<
			separator << "VRAM usage (MB)" <<
			separator << "RAM page (MB)" <<
			separator << "RAM physical (MB)" <<
			"\n";

		int index = 0;

		//For now we'll assume all buffers are the same size. Should not become an issue.
		for (int i = 0; i < m_fpsBuffer->m_data.size(); i++)
		{
			//Adjust index to the scrolling buffer
			index = (i + m_fpsBuffer->m_offset) % m_fpsBuffer->m_maxSize;

			//Data on the other lines
			file << i <<
				separator << m_fpsBuffer->m_data[index].x <<
				separator << m_fpsBuffer->m_data[index].y <<
				separator << m_fpsMinBuffer->m_data[index].y <<
				separator << m_fpsMaxBuffer->m_data[index].y <<
				separator << m_cpuUsageBuffer->m_data[index].y <<
				separator << m_gpuUsageBuffer->m_data[index].y <<
				separator << m_vramBuffer->m_data[index].y <<
				separator << m_ramPageBuffer->m_data[index].y <<
				separator << m_ramUsageBuffer->m_data[index].y <<
				"\n";
		}

		std::cout << "Recording saved to: " << fileName << "\n";
		file.close();
	}
	else
	{
		ErrorLogger::logError("Could not open benchmarking file. Perhaps the folder is missing");
	}
}

void Profiler::checkBenchmarkStart(std::string id)
{
	if (m_benchmarkStart > 0.0)
	{
		if (id == "Game Loop")
		{
			QueryPerformanceCounter(&m_benchmarkGameLoop);
		}
		else if (id == "Update")
		{
			QueryPerformanceCounter(&m_benchmarkUpdate);
		}
		else if (id == "Draw")
		{
			QueryPerformanceCounter(&m_benchmarkDraw);
		}
	}
}

void Profiler::benchmarkStopTimeStamp(std::string id)
{
	if (m_benchmarkStart > 0.0)
	{
		if (id == "Game Loop")
		{
			LARGE_INTEGER t;
			QueryPerformanceCounter(&t);
			LONGLONG micro = (t.QuadPart - m_benchmarkGameLoop.QuadPart) * 1000000;
			m_gameLoopTimes.push_back(micro / m_frequency.QuadPart * 0.001f);
		}
		else if (id == "Update")
		{
			LARGE_INTEGER t;
			QueryPerformanceCounter(&t);
			LONGLONG micro = (t.QuadPart - m_benchmarkUpdate.QuadPart) * 1000000;
			m_updateTimes.push_back(micro / m_frequency.QuadPart * 0.001f);
		}
		else if (id == "Draw")
		{
			LARGE_INTEGER t;
			QueryPerformanceCounter(&t);
			LONGLONG micro = (t.QuadPart - m_benchmarkDraw.QuadPart) * 1000000;
			m_drawTimes.push_back(micro / m_frequency.QuadPart * 0.001f);
		}
	}
}
