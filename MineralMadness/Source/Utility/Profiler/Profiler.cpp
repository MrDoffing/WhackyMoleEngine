#include "pch.h"
#include "Profiler.h"
#include "ErrorLogger.h"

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
