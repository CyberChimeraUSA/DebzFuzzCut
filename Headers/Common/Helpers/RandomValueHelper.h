#ifndef RANDOM_DATA_HELPERS
#define RANDOM_DATA_HELPERS

#include <random>

//-------------------------------------------
/// <summary>
/// Header-Only random value helper
/// </summary>
//-------------------------------------------
class RandomValueHelper
{
public:

	//-------------------------------------------
	/// <summary>
	/// Get random 32-bit number
	/// </summary>
	/// <returns></returns>
	//-------------------------------------------
	static uint32_t GetRandom32bitNumber()
	{
		std::random_device dev;
		std::mt19937 rng(dev());
		std::uniform_int_distribution<std::mt19937::result_type> dist6(1, 4294967295);
		auto retVal = dist6(rng);
		return retVal;
	}

	//-------------------------------------------
	/// <summary>
	/// Get random 64-bit number
	/// </summary>
	/// <returns></returns>
	//-------------------------------------------
	static uint64_t GetRandom64bitNumber()
	{
		std::random_device dev;
		std::mt19937_64 rng(dev());  // 64-bit Mersenne Twister
		std::uniform_int_distribution<uint64_t> dist(1, 0xffffffffffffffff);  // Full 64-bit range
		return dist(rng);
	}

	//-------------------------------------------
	/// <summary>
	/// Get random signed 64-bit number
	/// </summary>
	/// <returns></returns>
	//-------------------------------------------
	static int64_t GetRandomSigned64bitNumber()
	{
		std::random_device dev;
		std::mt19937_64 rng(dev());  // 64-bit Mersenne Twister
		std::uniform_int_distribution<int64_t> dist(-0xfffffffffffffff, 0xfffffffffffffff);  // Full 64-bit range
		return dist(rng);
	}

	//-------------------------------------------
	/// <summary>
	// Get random signed 64-bit number (greater than 0)
	/// </summary>
	/// <returns></returns>
	//-------------------------------------------
	static int64_t GetRandomSignedAboveZero64bitNumber()
	{
		std::random_device dev;
		std::mt19937_64 rng(dev());  // 64-bit Mersenne Twister
		std::uniform_int_distribution<int64_t> dist(1, 0xfffffffffffffff);  // Full 64-bit range
		return dist(rng);
	}
};

#endif