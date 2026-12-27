#ifndef DATASTORE_CONTAINER
#define DATASTORE_CONTAINER

#include <cstdint>
#include <memory>
#include <vector>
#include <mutex>
#include <map>
#include <tuple>
#include <unordered_map>
#include <algorithm>

#include "../Common/Helpers/HashHelper.h"

//-------------------------------------------
/// <summary>
/// std::unordered_map<std::tuple<T1, T2>, T3, HashHelper::TupleHash>
///		- void AddValue(T1 type1, T2 type2, T3 type3)
///		- bool EraseValueOfType_string(T1 type1, T2 type2)
///		- uint64_t GetSize()
///		- std::optional<T3> GetValue(T1 type1, T2 type2)
///		- std::unordered_map<std::tuple<T1, T2>, T3, HashHelper::TupleHash> GetValues()
/// </summary>
/// <typeparam name="T1"></typeparam>
/// <typeparam name="T2"></typeparam>
/// <typeparam name="T3"></typeparam>
//-------------------------------------------
template <typename T1, typename T2, typename T3>
class DataStoreContainerTuples
{
private:
	std::unordered_map<std::tuple<T1, T2>, T3, HashHelper::TupleHash> m_umapData;
	std::mutex m_mutex;

	static std::tuple<T1, T2> GetKey(T1 type1, T2 type2)
	{
		return std::make_tuple(type1, type2);
	}

public:
	void AddValue(T1 type1, T2 type2, T3 type3)
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		m_umapData[GetKey(type1, type2)] = type3;
	}

	bool EraseValue(T1 type1, T2 type2)
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		if (m_umapData.end() != m_umapData.find(GetKey(type1, type2)))
		{
			return m_umapData.erase(GetKey(type1, type2));
		}
		else
		{
			return false;
		}
	}

	uint64_t GetSize()
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		return m_umapData.size();
	}

	std::optional<T3> GetValue(T1 type1, T2 type2)
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		if (m_umapData.end() != m_umapData.find(GetKey(type1, type2)))
		{
			return m_umapData[GetKey(type1, type2)];
		}
		else
		{
			return std::nullopt;
		}
	}

	std::unordered_map<std::tuple<T1, T2>, T3, HashHelper::TupleHash> GetValues()
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		return m_umapData;
	}
};

//-------------------------------------------
/// <summary>
/// std::unordered_map <T1, std::vector<T2>>
///		- void AddValue(T1 type1, T2 type2)
///		- void AddValues(T1 type1, std::vector<T2> type2)
///		- bool EraseValueOfType_string(T1 type1, T2 type2)
///		- bool EraseValues(T1 type1)
///		- uint64_t GetSize()
///		- std::optional<std::vector<T2>> GetValue(T1 type1)
///		- std::unordered_map <T1, std::vector<T2>> GetValues()
/// </summary>
/// <typeparam name="T1"></typeparam>
/// <typeparam name="T2"></typeparam>
//-------------------------------------------
template <typename T1, typename T2>
class DataStoreContainerVectors
{
private:
	std::unordered_map <T1, std::vector<T2>> m_umapData;
	std::mutex m_mutex;
public:
	void AddValue(T1 type1, T2 type2)
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		m_umapData[type1].push_back(type2);
	}

	void AddValues(T1 type1, std::vector<T2> type2)
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		m_umapData[type1] = type2;
	}

	bool EraseValueOfType_string(T1 type1, T2 type2)
	{
		bool wasErased = false;
		std::lock_guard<std::mutex> lock(m_mutex);
		if (m_umapData.end() != m_umapData.find(type1))
		{
			std::vector<std::string>::iterator itr = m_umapData[type1].begin();
			while (itr != m_umapData[type1].end())
			{
				itr = std::find_if(m_umapData[type1].begin(), m_umapData[type1].end(), [&](const std::string& search)
					{
						return search == type2;
					});


				if (itr != m_umapData[type1].end())
				{
					itr = m_umapData[type1].erase(itr);
					wasErased = true;
				}
			}

			return wasErased;
		}
		else
		{
			return false;
		}
	}

	bool EraseValueOfType_uint32_t(T1 type1, T2 type2)
	{
		bool wasErased = false;
		std::lock_guard<std::mutex> lock(m_mutex);
		if (m_umapData.end() != m_umapData.find(type1))
		{
			std::vector<uint32_t>::iterator itr = m_umapData[type1].begin();
			while (itr != m_umapData[type1].end())
			{
				itr = std::find_if(m_umapData[type1].begin(), m_umapData[type1].end(), [&](const uint32_t& search)
					{
						return search == type2;
					});


				if (itr != m_umapData[type1].end())
				{
					itr = m_umapData[type1].erase(itr);
					wasErased = true;
				}
			}

			return wasErased;
		}
		else
		{
			return false;
		}
	}

	bool EraseValues(T1 type1)
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		if (m_umapData.end() != m_umapData.find(type1))
		{
			return m_umapData.erase(type1);
		}
		else
		{
			return false;
		}
	}

	uint64_t GetSize()
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		return m_umapData.size();
	}

	std::optional<std::vector<T2>> GetValue(T1 type1)
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		if (m_umapData.end() != m_umapData.find(type1))
		{
			return m_umapData[type1];
		}
		else
		{
			return std::nullopt;
		}
	}

	std::unordered_map <T1, std::vector<T2>> GetValues()
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		return m_umapData;
	}
};

//-------------------------------------------
/// <summary>
/// std::unordered_map <T1, T2>
///		- void AddValue(T1 type1, T2 type2)
///		- bool EraseValueOfType_string(T1 type1)
///		- uint64_t GetSize()
///		- std::optional<T2> GetValue(T1 type1)
///		- std::unordered_map <T1, T2> GetValues()
/// </summary>
/// <typeparam name="T1"></typeparam>
/// <typeparam name="T2"></typeparam>
//-------------------------------------------
template <typename T1, typename T2>
class DataStoreContainerScalars
{
private:
	std::unordered_map <T1, T2> m_umapData;
	std::mutex m_mutex;

public:
	void AddValue(T1 type1, T2 type2)
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		m_umapData[type1] = type2;
	}

	bool EraseValue(T1 type1)
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		if (m_umapData.end() != m_umapData.find(type1))
		{
			return m_umapData.erase(type1);
		}
		else
		{
			return false;
		}
	}

	uint64_t GetSize()
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		return m_umapData.size();
	}

	std::optional<T2> GetValue(T1 type1)
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		if (m_umapData.end() != m_umapData.find(type1))
		{
			return m_umapData[type1];
		}
		else
		{
			return std::nullopt;
		}
	}

	std::unordered_map <T1, T2> GetValues()
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		return m_umapData;
	}
};



#endif