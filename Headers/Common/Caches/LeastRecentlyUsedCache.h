#ifndef LEAST_RECENTLY_USED_CACHE
#define LEAST_RECENTLY_USED_CACHE

#include "../Helpers/HashHelper.h"
#include <list>

//-------------------------------------------
/// <summary>
/// Header-Only cache
/// </summary>
/// <typeparam name="Key"></typeparam>
/// <typeparam name="Value"></typeparam>
//-------------------------------------------
template <typename Key, typename Value>
class LeastRecentlyUsedCache
{
public:
	//-------------------------------------------
	/// <summary>
	/// Constructor
	/// </summary>
	/// <param name="capacity"></param>
	//-------------------------------------------
	explicit LeastRecentlyUsedCache(size_t capacity)
		: m_u64Capacity(capacity)
	{
	}

	//-------------------------------------------
	/// <summary>
	/// - Get value
	/// </summary>
	/// <param name="key"></param>
	/// <param name="outValue"></param>
	/// <returns></returns>
	//-------------------------------------------
	bool Get(const Key& key, Value& outValue)
	{
		auto it = m_umapCache.find(key);
		if (it == m_umapCache.end())
			return false;

		// Move accessed item to front (most recently used)
		m_listValues.splice(m_listValues.begin(), m_listValues, it->second);
		outValue = it->second->second;
		return true;
	}

	//-------------------------------------------
	/// <summary>
	/// - Put value
	/// </summary>
	/// <param name="key"></param>
	/// <param name="value"></param>
	//-------------------------------------------
	void Put(const Key& key, const Value& value)
	{
		auto it = m_umapCache.find(key);

		if (it != m_umapCache.end())
		{
			// Update existing entry
			it->second->second = value;
			m_listValues.splice(m_listValues.begin(), m_listValues, it->second);
			return;
		}

		// Insert new entry
		m_listValues.emplace_front(key, value);
		m_umapCache[key] = m_listValues.begin();

		// Evict LRU if needed
		if (m_umapCache.size() > m_u64Capacity)
		{
			auto last = m_listValues.end();
			--last;
			m_umapCache.erase(last->first);
			m_listValues.pop_back();
		}
	}

private:
	uint64_t m_u64Capacity;

	// Doubly-linked list of (key, value)
	std::list<std::pair<Key, Value>> m_listValues;

	// Map key → iterator into list
	std::unordered_map<Key, typename std::list<std::pair<Key, Value>>::iterator, HashHelper::TupleHash> m_umapCache;
};

#endif