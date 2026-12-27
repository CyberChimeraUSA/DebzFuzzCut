#ifndef HASH_HELPER
#define HASH_HELPER

#include <fstream>

//-------------------------------------------
/// <summary>
/// Header-Only hash helper
/// </summary>
//-------------------------------------------
class HashHelper
{
public:

	//-------------------------------------------
	/// <summary>
	/// Hash used in unordered maps
	/// </summary>
	//-------------------------------------------
	struct TupleHash {
		template<typename T1, typename T2>
		std::size_t operator()(const std::tuple<T1, T2>& t)const {
			auto h1 = std::hash<T1>{}(std::get<0>(t));
			auto h2 = std::hash<T2>{}(std::get<1>(t));
			return h1 ^ (h2 << 1);
		}
	};

	//-------------------------------------------
	/// <summary>
	/// Creates a FNV1 hash
	/// </summary>
	/// <param name="filename"></param>
	/// <returns></returns>
	//-------------------------------------------
	static uint64_t FNV1AHash(const std::string& filename)
	{
		const uint64_t fnvOffset = 14695981039346656037ULL;
		const uint64_t fnvPrime = 1099511628211Ull;
		uint64_t hash = fnvOffset;

		std::ifstream file(filename, std::ios::binary);

		if (!file.is_open())
		{
			return 0xDEADBEEFDEADBEEF;
		}

		char c;
		while (file.get(c))
			hash ^= static_cast<unsigned char>(c), hash *= fnvPrime;

		file.close();
		return hash;
	}
};

#endif