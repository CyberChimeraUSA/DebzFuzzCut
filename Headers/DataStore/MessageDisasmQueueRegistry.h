#ifndef MESSAGE_QUEUE_DISASM_REGISTRY
#define MESSAGE_QUEUE_DISASM_REGISTRY

#include <string>
#include <cstdint>
#include <memory>
#include <mutex>
#include <map>
#include <unordered_map>
#include <tuple>
#include <variant>
#include <future>

#include "../Common/Data/MessageData.h"
#include "../Common/MessageQueues/MessageQueue.h"
#include "../Common/Helpers/HashHelper.h"

#include "../Common/Data/DisasmJobData.h"

//-------------------------------------------
/// <summary>
/// Header-Only registry for storing message queue references
/// </summary>
//-------------------------------------------
class MessageDisasmQueueRegistry
{
public:

	//-------------------------------------------
	/// <summary>
	/// Get queue
	/// </summary>
	/// <param name="type"></param>
	/// <param name="id"></param>
	/// <returns></returns>
	//-------------------------------------------
	static std::optional<std::weak_ptr<MessageQueue<std::unique_ptr<DisasmJobData>>>> GetQueue(std::string type, uint32_t id)
	{
		auto key = GetKey(type, id);
		if (m_umapMessageQueues.end() != m_umapMessageQueues.find(key))
		{
			return m_umapMessageQueues[key];
		}

		return std::nullopt;
	}

	//-------------------------------------------
	/// <summary>
	/// Register queue
	///		- Example: "ErrorExecutive", 1
	///				   "ThreadMapExecutive", 12345
	///		           "ThreadMapExecutive", 56789
	/// </summary>
	/// <param name="type"></param>
	/// <param name="id"></param>
	//-------------------------------------------
	static void RegisterQueue(std::string type, uint32_t id, std::weak_ptr<MessageQueue<std::unique_ptr<DisasmJobData>>> queue)
	{
		auto key = GetKey(type,id);
		m_umapMessageQueues[key] = queue;
	}

	//-------------------------------------------
	/// <summary>
	/// Unregister queue
	///		- Example: "ErrorExecutive", 1
	///				   "ThreadMapExecutive", 12345
	///		           "ThreadMapExecutive", 56789
	/// </summary>
	/// <param name="type"></param>
	/// <param name="id"></param>
	/// <returns> 'true' if erased, 'false' otherwise</returns>
	//-------------------------------------------
	static bool UnregisterQueue(std::string type, uint32_t id)
	{
		auto key = GetKey(type, id);
		if (m_umapMessageQueues.end() != m_umapMessageQueues.find(key))
		{
			return m_umapMessageQueues.erase(key);
		}

		return false;
	}

private:

	//-------------------------------------------
	/// <summary>
	/// Get lookup key
	/// </summary>
	/// <param name="type"></param>
	/// <param name="id"></param>
	/// <returns></returns>
	//-------------------------------------------
	static std::tuple<std::string, uint32_t> GetKey(std::string type, uint32_t id)
	{
		return std::make_tuple(type, id);
	}
	
	//-------------------------------------------
	/// <summary>
	/// Shared map
	/// </summary>
	//-------------------------------------------
	static inline std::unordered_map<std::tuple<std::string, uint32_t>, std::weak_ptr<MessageQueue<std::unique_ptr<DisasmJobData>>>, HashHelper::TupleHash> m_umapMessageQueues;

};

#endif