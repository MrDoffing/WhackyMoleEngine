#pragma once
#include <condition_variable>
#include <functional>
#include <future>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>
class ThreadPool {
public:
	//Singleton
	static ThreadPool* getInstance();

	//Add work to work queue
	template<class F, class R = std::result_of_t<F& ()>>
	std::future<R> queue(F&& f) {
		// wrap the function object into a packaged task, splitting
		// execution from the return value:
		std::packaged_task<R()> packagedTask(std::forward<F>(f));

		auto returnValue = packagedTask.get_future(); // get the return value before we hand off the task
		{
			std::unique_lock<std::mutex> lock(m_queueMutex);
			m_workQueue.emplace_back(std::move(packagedTask)); // store the task<R()> as a task<void()>
		}
		m_newWorkFence.notify_one(); // wake a thread to work on the task

		return returnValue; // return the future result of the task
	}

	//Wait for all work to finish
	void WaitForAll();

	int nrOfWorkerThreads() const;
private:
	//Singleton
	static ThreadPool m_this;

	//ThreadPool
	ThreadPool();
	~ThreadPool();
	ThreadPool(const unsigned int nrOfWorkerThreads);
	bool m_close = false;

	//Queue
	std::deque<std::packaged_task<void()>> m_workQueue;
	std::mutex m_queueMutex;

	// Condition variable used to notify worker threads that new work is
	// available.
	std::condition_variable m_newWorkFence;

	// Worker threads.
	std::vector<std::thread> m_workerThreads;

	// Condition variable used to notify when all work is complete
	std::condition_variable m_workFinishedFence;

	//Thread work
	int nrOfWorkItems() const;

	void ThreadLoop();
};