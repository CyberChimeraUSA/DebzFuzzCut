#ifndef MESSAGE_QUEUE
#define MESSAGE_QUEUE

#include <queue>
#include <mutex>
#include <optional>
#include <atomic>
#include <condition_variable>
#include <iostream>

//-------------------------------------------
/// <summary>
/// Header-Only message queue
/// </summary>
//-------------------------------------------
template<typename T>
class MessageQueue
{
	std::queue<T> m_qMessageQueue;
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
	MessageQueue(uint64_t maxSize)
		:m_u64MaxCapacity(maxSize)
	{

	}

	//-------------------------------------------
	/// <summary>
	/// Destructor
	/// </summary>
	//-------------------------------------------
	~MessageQueue()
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
	void Push(T msg)
	{
		//Check if shudown was triggered before pushing
		if (m_bShutdownTriggered)
			return;

		//Checks if queue if full
		if (m_qMessageQueue.size() >= m_u64MaxCapacity)
			m_bQueueIsWaiting.store(true);

		std::unique_lock lock(m_mtxLock);

		//Blocks if we are at capacity
		m_cvQueueHasRoom.wait(lock, [this] { return m_qMessageQueue.size() < m_u64MaxCapacity || m_bShutdownTriggered.load(); });
		m_bQueueIsWaiting.store(false);

		//Check if shudown was triggered after pushing. Queue might be shutdown while blocked
		if (m_bShutdownTriggered)
			return;

		//Push to queue
		m_qMessageQueue.push({ std::move(msg) });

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
		m_cvMsgReady.wait(lock, [&] { return !m_qMessageQueue.empty() || m_bShutdownTriggered.load(); });

		if (m_bShutdownTriggered.load())
			return std::nullopt; // shutdown path

		T msg = std::move(m_qMessageQueue.front());
		m_qMessageQueue.pop();
		m_cvQueueHasRoom.notify_one();
		m_u64QueueSize.fetch_sub(1, std::memory_order_relaxed);
		return msg;
	}

	std::optional<T> PopWait(uint32_t waitMs)
	{
		std::unique_lock lock(m_mtxLock);
		auto hasData = m_cvMsgReady.wait_for(lock,std::chrono::milliseconds(waitMs), [&] { return !m_qMessageQueue.empty() || m_bShutdownTriggered.load(); });

		if (m_bShutdownTriggered.load() || !hasData)
			return std::nullopt; // shutdown/timeout path

		T msg = std::move(m_qMessageQueue.front());
		m_qMessageQueue.pop();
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