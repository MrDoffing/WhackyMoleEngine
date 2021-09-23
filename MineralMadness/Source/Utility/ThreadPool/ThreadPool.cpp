#include "pch.h"
#include "ThreadPool.h"

ThreadPool ThreadPool::m_this;

ThreadPool::ThreadPool()
{
	const unsigned int nrOfThreads = std::thread::hardware_concurrency();
	if (nrOfThreads == 0) 
		exit(-1);

	m_workerThreads.reserve((size_t)nrOfThreads);
	for (size_t i = 0; i < nrOfThreads; i++)
	{
		m_workerThreads.emplace_back(&ThreadPool::ThreadLoop, this);
	}
}

ThreadPool::~ThreadPool()
{
	WaitForAll();
	m_close = true;
	m_workQueue.clear();
	m_newWorkFence.notify_all();
	WaitForAll();
	for (size_t i = 0; i < m_workerThreads.size(); i++)
	{
		m_workerThreads[i].join();
	}
}

ThreadPool::ThreadPool(const unsigned int nrOfWorkerThreads)
{
	m_workerThreads.reserve((size_t)nrOfWorkerThreads);
	for (size_t i = 0; i < nrOfWorkerThreads; i++)
	{
		m_workerThreads.emplace_back(&ThreadPool::ThreadLoop, this);
	}
}

int ThreadPool::nrOfWorkItems() const
{
	return (int)m_workQueue.size();
}

void ThreadPool::WaitForAll()
{
	{
		std::unique_lock<std::mutex> lock(m_queueMutex);
		if (!m_workQueue.empty()) 
		{
			m_workFinishedFence.wait(lock, [this] { return m_workQueue.empty() && !m_nrOfWorkingThreads; });
		}
	}
}

int ThreadPool::nrOfWorkerThreads() const
{
	return (int)m_workerThreads.size();
}

void ThreadPool::ThreadLoop()
{
	std::packaged_task<void()> work;
	while (true) 
	{
		{
			//Lock
			std::unique_lock<std::mutex> lock(m_queueMutex);

			//Wait for work
			m_newWorkFence.wait(lock, [this] {return m_close || (!m_workQueue.empty()); });

			//Exit?
			if (m_close) 
			{
				break;
			}

			//Get the work
			m_nrOfWorkingThreads++;
			work = std::move(m_workQueue.front());
			m_workQueue.pop_front();
		}

		//Do the work
		if (work.valid()) 
		{
			work();
			m_nrOfWorkingThreads--;
			m_workFinishedFence.notify_all();
		}
		else 
		{
			return;
		}
	}
}

ThreadPool* ThreadPool::getInstance()
{
	return &m_this;
}
