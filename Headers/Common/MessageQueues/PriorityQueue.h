#ifndef PRIORITY_QUEUE
#define PRIORITY_QUEUE

#include <queue>
#include <mutex>
#include <optional>
#include <atomic>
#include <condition_variable>
#include <iostream>

//-------------------------------------------
/// <summary>
/// Header-Only priority message queue
/// </summary>
//-------------------------------------------
template<typename T>
class PriorityQueue
{
	struct PrioritizedMessage
	{
		int priority;
		T message;

		// Higher priority value = dequeued first
		bool operator<(const PrioritizedMessage& other) const
		{
			return priority < other.priority;
		}
	};

	std::priority_queue<PrioritizedMessage> m_pqMessageQueue;
	std::mutex m_mtxLock;
	std::condition_variable m_cvMsgReady;
	std::condition_variable m_cvQueueHasRoom;
	std::atomic<bool> m_bShutdownTriggered{ false };
	std::atomic<bool> m_bQueueIsWaiting{ false };
	uint64_t m_u64MaxCapacity = 100;
	std::atomic<uint64_t> m_u64QueueSize{ 0 };

public:

	//-------------------------------------------
	/// <summary>
	/// Constructor
	/// </summary>
	/// <param name="maxSize"></param>
	//-------------------------------------------
	PriorityQueue(uint64_t maxSize)
		:m_u64MaxCapacity(maxSize)
	{

	}

	//-------------------------------------------
	/// <summary>
	/// Destructor
	/// </summary>
	//-------------------------------------------
	~PriorityQueue()
	{
		Shutdown();
	}

	//-------------------------------------------
	/// <summary>
	/// Shutdown logic
	/// </summary>
	//-------------------------------------------
	void Shutdown()
	{
		std::lock_guard lock(m_mtxLock);
		if (m_bShutdownTriggered.load())
			return;

		m_bShutdownTriggered.store(true);
		m_cvMsgReady.notify_all();
		m_cvQueueHasRoom.notify_all();
	}

	//-------------------------------------------
	/// <summary>
	/// Push message logic
	/// </summary>
	/// <param name="msg"></param>
	/// <param name="priority"></param>
	//-------------------------------------------
	void Push(T msg, int priority = 0)
	{
		//Check if shudown was triggered before pushing
		if (m_bShutdownTriggered)
			return;

		//Checks if queue if full
		if (m_pqMessageQueue.size() >= m_u64MaxCapacity)
			m_bQueueIsWaiting.store(true);

		std::unique_lock lock(m_mtxLock);

		//Blocks if we are at capacity
		m_cvQueueHasRoom.wait(lock, [this] { return m_pqMessageQueue.size() < m_u64MaxCapacity || m_bShutdownTriggered.load(); });
		m_bQueueIsWaiting.store(false);

		//Check if shudown was triggered after pushing. Queue might be shutdown while blocked
		if (m_bShutdownTriggered)
			return;

		//Push to queue
		m_pqMessageQueue.push({ priority, std::move(msg) });

		m_u64QueueSize.fetch_add(1, std::memory_order_relaxed);
		m_cvMsgReady.notify_one();
	}

	//-------------------------------------------
	/// <summary>
	/// Pop message logic
	///   - Returns nullopt on shutdown
	/// </summary>
	/// <returns></returns>
	//-------------------------------------------
	std::optional<T> Pop()
	{
		std::unique_lock lock(m_mtxLock);

		//Blocks if we are empty
		m_cvMsgReady.wait(lock, [&] { return !m_pqMessageQueue.empty() || m_bShutdownTriggered.load(); });

		if (m_bShutdownTriggered.load())
			return std::nullopt; // shutdown path

		T msg = std::move(const_cast<T&>(m_pqMessageQueue.top().message));
		m_pqMessageQueue.pop();
		m_cvQueueHasRoom.notify_one();
		m_u64QueueSize.fetch_sub(1, std::memory_order_relaxed);
		return msg;
	}

	//Metrics
	uint64_t GetMetricsCurrentQueueCount() { return m_u64QueueSize.load(); }

	//Status
	uint64_t GetStatusIsWaiting() { return m_bQueueIsWaiting.load(); }
};


#endif